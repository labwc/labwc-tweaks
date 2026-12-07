// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QSlider>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include "accel-curve-editor.h"
#include "libinput-devices.h"
#include "mouse.h"
#include "settings.h"
#include "tap.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1016-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <libinput>\n"
                "    <device category=\"default\">\n"
                "      <naturalScroll>no</naturalScroll>\n"
                "      <tap>yes</tap>\n"
                "    </device>\n"
                "    <device category=\"touchpad\" naturalScroll=\"no\">\n"
                "      <tap>yes</tap>\n"
                "      <pointerSpeed>0.3</pointerSpeed>\n"
                "      <disableWhileTyping>yes</disableWhileTyping>\n"
                "      <scrollFactor>1.5</scrollFactor>\n"
                "    </device>\n"
                "    <device category=\"non-touch\">\n"
                "      <accelProfile>flat</accelProfile>\n"
                "    </device>\n"
                "  </libinput>\n"
                "</labwc_config>\n";
    }

    plan(25);

    std::vector<std::shared_ptr<Setting>> settings;
    settingsInit(&settings);
    ok1(xml_init(filename));

    Mouse page;
    page.activate();

    auto *profileCombo = page.findChild<QComboBox *>("deviceProfileCombo");
    ok1(profileCombo && profileCombo->count() == 3);
    ok1(profileCombo->itemData(0).toString() == "default");
    ok1(profileCombo->itemData(1).toString() == "touchpad");
    ok1(profileCombo->itemData(2).toString() == "non-touch");
    ok1(!page.findChild<QCheckBox *>("naturalScroll")->isChecked());

    // Switch to touchpad profile and verify UI updates
    profileCombo->setCurrentIndex(1);
    ok1(!page.findChild<QCheckBox *>("naturalScroll")->isChecked());
    ok1(page.findChild<QSlider *>("pointerSpeed")->value() == 3);
    ok1(page.findChild<QDoubleSpinBox *>("scrollFactor")->value() == 1.5);

    // Edit touchpad profile and apply twice (idempotent)
    page.findChild<QCheckBox *>("naturalScroll")->setChecked(true);
    page.findChild<QCheckBox *>("threeFingerDrag")->setChecked(true);
    page.findChild<QDoubleSpinBox *>("scrollFactor")->setValue(2.0);
    page.onApply();
    page.onApply();
    xml_save();
    xml_finish();

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string xmlText = ss.str();
        ok1(xmlText.find("naturalScroll=\"no\"") == std::string::npos);
        ok1(xmlText.find("<naturalScroll>yes</naturalScroll>") != std::string::npos);
    }

    // Verify default was not overwritten and touchpad + non-touch persisted
    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));

    QVector<LibinputDeviceProfile> extra = loadExtraLibinputProfiles();
    ok1(extra.size() == 2);
    ok1(extra[0].category == "touchpad" && extra[0].naturalScroll && extra[0].threeFingerDrag
        && extra[0].scrollFactor == 2.0f);
    ok1(extra[1].category == "non-touch" && extra[1].accelProfile == "flat");

    // Add a new custom device profile and remove non-touch
    LibinputDeviceProfile custom;
    custom.category = "Logitech MX Master";
    custom.naturalScroll = true;
    custom.accelProfile = "flat";
    custom.isNew = true;
    custom.dirty = true;
    extra.append(custom);

    QVector<void *> deleted;
    deleted.append(extra[1].xmlNodePtr);
    extra.removeAt(1);
    saveExtraLibinputProfiles(extra, deleted);
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    QVector<LibinputDeviceProfile> reloaded = loadExtraLibinputProfiles();
    ok1(reloaded.size() == 2);
    ok1(reloaded[1].category == "Logitech MX Master" && reloaded[1].naturalScroll
        && reloaded[1].accelProfile == "flat");
    xml_finish();

    // Multi-device custom acceleration curve when touchpad precedes default
    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <libinput>\n"
                "    <device category=\"touchpad\">\n"
                "      <accelProfile>custom</accelProfile>\n"
                "      <motionCurve step=\"0.5\" points=\"0 0.5\"/>\n"
                "    </device>\n"
                "    <device category=\"default\">\n"
                "      <accelProfile>custom</accelProfile>\n"
                "      <motionCurve><step>0.25</step><points>0 0.4 1.0</points></motionCurve>\n"
                "    </device>\n"
                "  </libinput>\n"
                "</labwc_config>\n";
    }

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));
    AccelCurveData loadedCurve = loadDefaultAccelCurve(QStringLiteral("motionCurve"));
    ok1(loadedCurve.defined && loadedCurve.step == "0.25"
        && loadedCurve.points == "0 0.4 1.0");

    Mouse curvePage;
    curvePage.activate();
    auto *motionEditor = curvePage.findChild<AccelCurveEditor *>("motionCurve");
    ok1(motionEditor && motionEditor->findChild<QGroupBox *>("defined")->isChecked()
        && motionEditor->findChild<QLineEdit *>("step")->text() == "0.25"
        && motionEditor->findChild<QLineEdit *>("points")->text() == "0 0.4 1.0");

    motionEditor->findChild<QLineEdit *>("points")->setText("0 0.6 1.2");
    curvePage.onApply();
    xml_save();
    xml_finish();

    std::string curveSavedText;
    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        curveSavedText = ss.str();
    }

    ok1(xml_init(filename));
    ok1(loadDefaultAccelCurve(QStringLiteral("motionCurve")).points == "0 0.6 1.2"
        && curveSavedText.find("points=\"0 0.5\"") != std::string::npos);

    saveDefaultAccelCurve(QStringLiteral("motionCurve"), false, QString(), QString());
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    ok1(!loadDefaultAccelCurve(QStringLiteral("motionCurve")).defined
        && QString(xml_get("points.motionCurve.device.libinput.labwc_config")) == "0 0.5");
    xml_finish();

    unlink(filename);
    return exit_status();
}
