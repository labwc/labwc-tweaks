// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <fstream>
#include <memory>
#include <unistd.h>
#include <vector>
#include "behaviour.h"
#include "keyboard.h"
#include "settings.h"
#include "tap.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1009-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <core>\n"
                "    <adaptiveSync>fullscreen</adaptiveSync>\n"
                "    <allowTearing>yes</allowTearing>\n"
                "    <primarySelection>no</primarySelection>\n"
                "    <xwaylandPersistence>yes</xwaylandPersistence>\n"
                "    <autoEnableOutputs>no</autoEnableOutputs>\n"
                "    <reuseOutputMode>yes</reuseOutputMode>\n"
                "    <promptCommand>labwc-nag</promptCommand>\n"
                "  </core>\n"
                "  <snapping>\n"
                "    <range inner=\"12\" outer=\"18\"/>\n"
                "    <overlay enabled=\"yes\">\n"
                "      <delay inner=\"350\" outer=\"450\"/>\n"
                "    </overlay>\n"
                "  </snapping>\n"
                "  <menu>\n"
                "    <showIcons>no</showIcons>\n"
                "    <ignoreButtonReleasePeriod>400</ignoreButtonReleasePeriod>\n"
                "  </menu>\n"
                "  <keyboard>\n"
                "    <layoutScope>window</layoutScope>\n"
                "  </keyboard>\n"
                "</labwc_config>\n";
    }

    plan(27);

    std::vector<std::shared_ptr<Setting>> settings;
    settingsInit(&settings);
    ok1(xml_init(filename));

    Behaviour behaviourPage;
    behaviourPage.activate();
    Keyboard keyboardPage;
    keyboardPage.activate();

    ok1(behaviourPage.findChild<QComboBox *>("adaptiveSync")->currentData().toString()
        == "fullscreen");
    ok1(behaviourPage.findChild<QCheckBox *>("allowTearing")->isChecked());
    ok1(!behaviourPage.findChild<QCheckBox *>("primarySelection")->isChecked());
    ok1(behaviourPage.findChild<QCheckBox *>("xwaylandPersistence")->isChecked());
    ok1(!behaviourPage.findChild<QCheckBox *>("autoEnableOutputs")->isChecked());
    ok1(behaviourPage.findChild<QCheckBox *>("reuseOutputMode")->isChecked());
    ok1(behaviourPage.findChild<QLineEdit *>("promptCommand")->text() == "labwc-nag");
    ok1(behaviourPage.findChild<QSpinBox *>("snapRangeInner")->value() == 12);
    ok1(behaviourPage.findChild<QSpinBox *>("snapRangeOuter")->value() == 18);
    ok1(behaviourPage.findChild<QSpinBox *>("snapOverlayDelayInner")->value() == 350);
    ok1(behaviourPage.findChild<QSpinBox *>("snapOverlayDelayOuter")->value() == 450);
    ok1(!behaviourPage.findChild<QCheckBox *>("menuShowIcons")->isChecked());
    ok1(behaviourPage.findChild<QSpinBox *>("menuIgnoreButtonReleasePeriod")->value() == 400);
    ok1(keyboardPage.findChild<QComboBox *>("layoutScope")->currentData().toString() == "window");

    // Modify values and apply
    behaviourPage.findChild<QComboBox *>("adaptiveSync")->setCurrentIndex(1); // yes
    behaviourPage.findChild<QCheckBox *>("allowTearing")->setChecked(false);
    behaviourPage.findChild<QCheckBox *>("primarySelection")->setChecked(true);
    behaviourPage.findChild<QLineEdit *>("promptCommand")->setText("swaynag");
    behaviourPage.findChild<QSpinBox *>("snapRangeInner")->setValue(15);
    behaviourPage.findChild<QSpinBox *>("snapRangeOuter")->setValue(25);
    behaviourPage.findChild<QSpinBox *>("snapOverlayDelayInner")->setValue(600);
    behaviourPage.findChild<QSpinBox *>("snapOverlayDelayOuter")->setValue(700);
    behaviourPage.findChild<QCheckBox *>("menuShowIcons")->setChecked(true);
    behaviourPage.findChild<QSpinBox *>("menuIgnoreButtonReleasePeriod")->setValue(300);
    keyboardPage.findChild<QComboBox *>("layoutScope")->setCurrentIndex(0); // global

    behaviourPage.onApply();
    keyboardPage.onApply();
    xml_save();
    xml_finish();

    // Reload and verify
    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));

    Behaviour reloadedBeh;
    reloadedBeh.activate();
    Keyboard reloadedKbd;
    reloadedKbd.activate();

    ok1(reloadedBeh.findChild<QComboBox *>("adaptiveSync")->currentData().toString() == "yes");
    ok1(!reloadedBeh.findChild<QCheckBox *>("allowTearing")->isChecked());
    ok1(reloadedBeh.findChild<QCheckBox *>("primarySelection")->isChecked());
    ok1(reloadedBeh.findChild<QLineEdit *>("promptCommand")->text() == "swaynag");
    ok1(reloadedBeh.findChild<QSpinBox *>("snapRangeInner")->value() == 15);
    ok1(reloadedBeh.findChild<QSpinBox *>("snapRangeOuter")->value() == 25);
    ok1(reloadedBeh.findChild<QSpinBox *>("snapOverlayDelayInner")->value() == 600);
    ok1(reloadedBeh.findChild<QSpinBox *>("snapOverlayDelayOuter")->value() == 700);
    ok1(reloadedBeh.findChild<QCheckBox *>("menuShowIcons")->isChecked());
    ok1(reloadedBeh.findChild<QSpinBox *>("menuIgnoreButtonReleasePeriod")->value() == 300);
    ok1(reloadedKbd.findChild<QComboBox *>("layoutScope")->currentData().toString() == "global");

    xml_finish();
    unlink(filename);
    return exit_status();
}
