// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QGroupBox>
#include <QLineEdit>
#include <QSlider>
#include <QTemporaryDir>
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

    plan(46);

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

    // Switch to non-touch profile and verify touchpad-only controls are disabled
    profileCombo->setCurrentIndex(2);
    ok1(!page.findChild<QCheckBox *>("tap")->isEnabled()
        && !page.findChild<QCheckBox *>("tapAndDrag")->isEnabled()
        && !page.findChild<QCheckBox *>("dragLock")->isEnabled()
        && !page.findChild<QCheckBox *>("threeFingerDrag")->isEnabled()
        && !page.findChild<QCheckBox *>("disableWhileTyping")->isEnabled()
        && !page.findChild<QComboBox *>("tapButtonMap")->isEnabled()
        && !page.findChild<QComboBox *>("clickMethod")->isEnabled()
        && !page.findChild<QComboBox *>("sendEventsMode")->isEnabled());
    ok1(page.findChild<QCheckBox *>("middleEmulation")->isEnabled()
        && page.findChild<QSlider *>("pointerSpeed")->isEnabled()
        && page.findChild<QComboBox *>("scrollMethod")->isEnabled());

    // Switch to touchpad profile and verify UI updates and re-enables touchpad controls
    profileCombo->setCurrentIndex(1);
    ok1(page.findChild<QCheckBox *>("tap")->isEnabled()
        && page.findChild<QComboBox *>("clickMethod")->isEnabled());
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

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string mxText = ss.str();
        const std::size_t mxPos = mxText.find("category=\"Logitech MX Master\"");
        const std::size_t mxEnd = mxPos != std::string::npos ? mxText.find("</device>", mxPos)
                                                            : std::string::npos;
        const std::string mxSlice =
                (mxPos != std::string::npos && mxEnd != std::string::npos)
                ? mxText.substr(mxPos, mxEnd - mxPos)
                : std::string();
        ok1(!mxSlice.empty() && mxSlice.find("<tap>") == std::string::npos
            && mxSlice.find("<threeFingerDrag>") == std::string::npos
            && mxSlice.find("<disableWhileTyping>") == std::string::npos);
    }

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

    // Non-touch diff isolation + preserving default edits across profile switches back to index 0
    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <libinput>\n"
                "    <device category=\"default\">\n"
                "      <naturalScroll>no</naturalScroll>\n"
                "    </device>\n"
                "    <device category=\"non-touch\">\n"
                "      <accelProfile>flat</accelProfile>\n"
                "    </device>\n"
                "  </libinput>\n"
                "</labwc_config>\n";
    }

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));

    {
        Mouse isoPage;
        isoPage.activate();
        auto *combo = isoPage.findChild<QComboBox *>("deviceProfileCombo");
        isoPage.findChild<QCheckBox *>("leftHanded")->setChecked(true);
        combo->setCurrentIndex(1); // non-touch
        isoPage.findChild<QSlider *>("pointerSpeed")->setValue(-3);
        isoPage.findChild<QCheckBox *>("middleEmulation")->setChecked(true);
        combo->setCurrentIndex(0); // switch back to default before Apply
        isoPage.onApply();
        xml_save();
    }
    xml_finish();

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string isoXml = ss.str();
        const std::size_t defPos = isoXml.find("category=\"default\"");
        const std::size_t defEnd = defPos != std::string::npos ? isoXml.find("</device>", defPos)
                                                              : std::string::npos;
        const std::string defSlice =
                (defPos != std::string::npos && defEnd != std::string::npos)
                ? isoXml.substr(defPos, defEnd - defPos)
                : std::string();
        ok1(defSlice.find("<leftHanded>yes</leftHanded>") != std::string::npos);

        const std::size_t ntPos = isoXml.find("category=\"non-touch\"");
        const std::size_t ntEnd = ntPos != std::string::npos ? isoXml.find("</device>", ntPos)
                                                            : std::string::npos;
        const std::string ntSlice =
                (ntPos != std::string::npos && ntEnd != std::string::npos)
                ? isoXml.substr(ntPos, ntEnd - ntPos)
                : std::string();
        ok1(ntSlice.find("<accelProfile>flat</accelProfile>") != std::string::npos
            && ntSlice.find("<pointerSpeed>-0.3</pointerSpeed>") != std::string::npos
            && ntSlice.find("<middleEmulation>yes</middleEmulation>") != std::string::npos);
        ok1(ntSlice.find("<tap>") == std::string::npos
            && ntSlice.find("<tapButtonMap>") == std::string::npos
            && ntSlice.find("<tapAndDrag>") == std::string::npos
            && ntSlice.find("<threeFingerDrag>") == std::string::npos
            && ntSlice.find("<disableWhileTyping>") == std::string::npos
            && ntSlice.find("<clickMethod>") == std::string::npos
            && ntSlice.find("<sendEventsMode>") == std::string::npos
            && ntSlice.find("<scrollMethod>") == std::string::npos);
    }

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));
    {
        const LibinputDeviceProfile defReloaded = loadDefaultLibinputProfile();
        const QVector<LibinputDeviceProfile> extraReloaded = loadExtraLibinputProfiles();
        ok1(defReloaded.leftHanded && extraReloaded.size() == 1
            && qFuzzyCompare(extraReloaded[0].pointerSpeed + 10.0f, -0.3f + 10.0f)
            && extraReloaded[0].middleEmulation);
    }
    xml_finish();

    // scrollButton UI + XML persistence (including non-touch scope isolation)
    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <libinput>\n"
                "    <device category=\"default\">\n"
                "      <naturalScroll>no</naturalScroll>\n"
                "    </device>\n"
                "    <device category=\"non-touch\">\n"
                "      <accelProfile>flat</accelProfile>\n"
                "    </device>\n"
                "  </libinput>\n"
                "</labwc_config>\n";
    }

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));
    {
        Mouse sbPage;
        sbPage.activate();
        auto *profile = sbPage.findChild<QComboBox *>("deviceProfileCombo");
        profile->setCurrentIndex(1); // non-touch
        auto *smCombo = sbPage.findChild<QComboBox *>("scrollMethod");
        auto *sbCombo = sbPage.findChild<QComboBox *>("scrollButton");
        ok1(!sbCombo->isEnabled());

        smCombo->setCurrentIndex(smCombo->findData("onbutton"));
        ok1(sbCombo->isEnabled());
        sbCombo->setCurrentIndex(sbCombo->findData(274));
        sbPage.onApply();
        xml_save();
    }
    xml_finish();

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string sbXml = ss.str();
        ok1(sbXml.find("<scrollMethod>onbutton</scrollMethod>") != std::string::npos
            && sbXml.find("<scrollButton>274</scrollButton>") != std::string::npos
            && sbXml.find("<tap>") == std::string::npos);
    }

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));
    {
        const QVector<LibinputDeviceProfile> reloadedSb = loadExtraLibinputProfiles();
        ok1(reloadedSb.size() == 1 && reloadedSb[0].scrollMethod == "onbutton"
            && reloadedSb[0].scrollButton == 274);

        Mouse sbPage2;
        sbPage2.activate();
        auto *profile2 = sbPage2.findChild<QComboBox *>("deviceProfileCombo");
        profile2->setCurrentIndex(1);
        auto *smCombo2 = sbPage2.findChild<QComboBox *>("scrollMethod");
        auto *sbCombo2 = sbPage2.findChild<QComboBox *>("scrollButton");
        smCombo2->setCurrentIndex(smCombo2->findData("none"));
        ok1(!sbCombo2->isEnabled());
        sbPage2.onApply();
        xml_save();
    }
    xml_finish();

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        const std::string sbClearedXml = ss.str();
        // Verify <scrollButton> was removed when scrollMethod changed away from onbutton
        ok1(sbClearedXml.find("<scrollButton>") == std::string::npos);
    }

    // Sysfs pointing-device detection + graceful missing-path fallback
    QTemporaryDir mockDir;
    ok1(mockDir.isValid());
    auto formatKeyBitmap = [](int bit) {
        static constexpr int kBits = static_cast<int>(sizeof(unsigned long) * 8);
        const int wordIdx = bit / kBits;
        const qulonglong mask = 1ULL << (bit % kBits);
        QStringList words;
        words << QString::number(mask, 16);
        for (int i = 0; i < wordIdx; ++i) {
            words << QStringLiteral("0");
        }
        return words.join(QLatin1Char(' '));
    };
    auto writeMockEvent = [&](const QString &ev, const QString &name, const QString &rel,
                              const QString &abs, const QString &key) {
        const QString capDir = mockDir.filePath(ev + QStringLiteral("/device/capabilities"));
        QDir().mkpath(capDir);
        auto writeTxt = [](const QString &p, const QString &txt) {
            QFile f(p);
            if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
                f.write(txt.toUtf8());
            }
        };
        writeTxt(mockDir.filePath(ev + QStringLiteral("/device/name")), name + QStringLiteral("\n"));
        writeTxt(capDir + QStringLiteral("/rel"), rel + QStringLiteral("\n"));
        writeTxt(capDir + QStringLiteral("/abs"), abs + QStringLiteral("\n"));
        writeTxt(capDir + QStringLiteral("/key"), key + QStringLiteral("\n"));
    };

    writeMockEvent(QStringLiteral("event0"), QStringLiteral("USB Keyboard"), QStringLiteral("0"),
                   QStringLiteral("0"), formatKeyBitmap(30));
    writeMockEvent(QStringLiteral("event1"), QStringLiteral("Example Trackball Mouse"),
                   QStringLiteral("1943"), QStringLiteral("0"), formatKeyBitmap(272));
    writeMockEvent(QStringLiteral("event2"), QStringLiteral("Consumer Control"),
                   QStringLiteral("1040"), QStringLiteral("0"), formatKeyBitmap(115));
    writeMockEvent(QStringLiteral("event3"), QStringLiteral("Example Touchpad"),
                   QStringLiteral("0"), QStringLiteral("3"), formatKeyBitmap(325));
    writeMockEvent(QStringLiteral("event4"), QStringLiteral("Example Trackball Mouse"),
                   QStringLiteral("3"), QStringLiteral("0"), formatKeyBitmap(272));

    const QStringList detected = detectInputDeviceNames(mockDir.path());
    ok1(detected == QStringList({ QStringLiteral("Example Trackball Mouse"),
                                  QStringLiteral("Example Touchpad") }));
    ok1(detectInputDeviceNames(mockDir.filePath(QStringLiteral("missing"))).isEmpty());
    unlink(filename);
    return exit_status();
}
