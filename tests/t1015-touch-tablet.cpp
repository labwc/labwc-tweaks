// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QTableWidget>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include "libinput-devices.h"
#include "settings.h"
#include "tablet-config.h"
#include "tablet.h"
#include "tap.h"
#include "touchscreen.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1015-XXXXXX";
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
                "      <calibrationMatrix>1 0 0 0 1 0</calibrationMatrix>\n"
                "    </device>\n"
                "    <device category=\"touchpad\">\n"
                "      <calibrationMatrix>-1 0 1 0 -1 1</calibrationMatrix>\n"
                "    </device>\n"
                "  </libinput>\n"
                "  <touch>\n"
                "    <deviceName>ELAN2514:00</deviceName>\n"
                "    <mapToOutput>eDP-1</mapToOutput>\n"
                "    <mouseEmulation>yes</mouseEmulation>\n"
                "  </touch>\n"
                "  <tablet rotate=\"90\" mouseEmulation=\"yes\">\n"
                "    <mapToOutput>HDMI-A-1</mapToOutput>\n"
                "    <area top=\"1.5\" left=\"2.5\" width=\"150.0\" height=\"100.0\"/>\n"
                "    <map button=\"Tip\" to=\"Left\"/>\n"
                "    <map button=\"Stylus\" to=\"Right\"/>\n"
                "  </tablet>\n"
                "  <tabletTool motion=\"relative\" relativeMotionSensitivity=\"1.8\"/>\n"
                "</labwc_config>\n";
    }

    plan(26);

    std::vector<std::shared_ptr<Setting>> settings;
    settingsInit(&settings);
    ok1(xml_init(filename));

    Touchscreen touchPage;
    touchPage.activate();
    Tablet tabletPage;
    tabletPage.activate();

    ok1(touchPage.findChild<QComboBox *>("calibrationMatrix")->currentData().toString()
        == "1 0 0 0 1 0");
    ok1(touchPage.findChild<QLineEdit *>("touchDeviceName")->text() == "ELAN2514:00");
    ok1(touchPage.findChild<QLineEdit *>("touchMapToOutput")->text() == "eDP-1");
    ok1(touchPage.findChild<QCheckBox *>("touchMouseEmulation")->isChecked());

    ok1(tabletPage.findChild<QComboBox *>("rotate")->currentData().toInt() == 90);
    ok1(tabletPage.findChild<QLineEdit *>("mapToOutput")->text() == "HDMI-A-1");
    ok1(tabletPage.findChild<QCheckBox *>("mouseEmulation")->isChecked());
    ok1(tabletPage.findChild<QDoubleSpinBox *>("areaTop")->value() == 1.5);
    ok1(tabletPage.findChild<QDoubleSpinBox *>("areaWidth")->value() == 150.0);
    ok1(tabletPage.findChild<QTableWidget *>("mapsTable")->rowCount() == 2);
    ok1(tabletPage.findChild<QComboBox *>("toolMotion")->currentData().toString() == "relative");
    ok1(qFuzzyCompare(tabletPage.findChild<QDoubleSpinBox *>("relativeMotionSensitivity")->value(), 1.8));

    // Edit both pages and apply twice (idempotent)
    auto *calCombo = touchPage.findChild<QComboBox *>("calibrationMatrix");
    calCombo->setCurrentIndex(calCombo->findData("0 -1 1 1 0 0")); // Left
    touchPage.findChild<QLineEdit *>("touchDeviceName")->setText("WACOM-TOUCH");
    touchPage.findChild<QCheckBox *>("touchMouseEmulation")->setChecked(false);
    tabletPage.findChild<QComboBox *>("rotate")->setCurrentIndex(2); // 180
    tabletPage.findChild<QLineEdit *>("mapToOutput")->setText("DP-1");
    tabletPage.findChild<QComboBox *>("toolMotion")->setCurrentIndex(0); // absolute
    tabletPage.findChild<QDoubleSpinBox *>("areaHeight")->setValue(120.0);

    touchPage.onApply();
    touchPage.onApply();
    tabletPage.onApply();
    tabletPage.onApply();
    xml_save();
    xml_finish();

    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));

    Touchscreen reloadedTouch;
    reloadedTouch.activate();
    ok1(reloadedTouch.findChild<QComboBox *>("calibrationMatrix")->currentData().toString()
        == "0 -1 1 1 0 0");
    ok1(loadDefaultCalibrationMatrix() == "0 -1 1 1 0 0");
    ok1(QString(xml_get("calibrationMatrix.device.libinput.labwc_config")) == "-1 0 1 0 -1 1");
    ok1(reloadedTouch.findChild<QLineEdit *>("touchDeviceName")->text() == "WACOM-TOUCH");
    ok1(!reloadedTouch.findChild<QCheckBox *>("touchMouseEmulation")->isChecked());

    TabletConfig cfg = loadTabletConfig();
    ok1(cfg.rotate == 180 && cfg.mouseEmulation && cfg.mapToOutput == "DP-1");
    ok1(cfg.areaTop == 1.5 && cfg.areaHeight == 120.0);
    ok1(cfg.maps.size() == 2 && cfg.maps[0].button == "Tip");
    ok1(cfg.toolMotion == "absolute" && qFuzzyCompare(cfg.relativeMotionSensitivity, 1.8));

    // Resetting area to all zeros removes <area> from XML
    cfg.areaTop = 0.0;
    cfg.areaLeft = 0.0;
    cfg.areaWidth = 0.0;
    cfg.areaHeight = 0.0;
    cfg.tabletDirty = true;
    saveTabletConfig(cfg);
    xml_save();
    xml_finish();

    {
        std::ifstream in(filename);
        std::ostringstream ss;
        ss << in.rdbuf();
        ok1(ss.str().find("<area") == std::string::npos);
    }

    ok1(xml_init(filename));
    TabletConfig zeroReloaded = loadTabletConfig();
    ok1(zeroReloaded.areaTop == 0.0 && zeroReloaded.areaWidth == 0.0
        && zeroReloaded.rotate == 180);
    xml_finish();

    unlink(filename);
    return exit_status();
}
