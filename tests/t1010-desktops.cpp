// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QSpinBox>
#include <fstream>
#include <unistd.h>
#include "desktops-config.h"
#include "desktops.h"
#include "tap.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1010-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <desktops number=\"4\" popupTime=\"500\" prefix=\"ws\"/>\n"
                "</labwc_config>\n";
    }

    plan(14);

    ok1(xml_init(filename));
    Desktops page;
    page.activate();

    ok1(page.findChild<QSpinBox *>("popupTime")->value() == 500);
    ok1(page.findChild<QRadioButton *>("modeNumbered")->isChecked());
    ok1(page.findChild<QSpinBox *>("workspaceNumber")->value() == 4);
    ok1(page.findChild<QLineEdit *>("workspacePrefix")->text() == "ws");

    // Untouched apply should not change attribute-form node
    page.onApply();

    // Switch to named workspaces and apply
    page.findChild<QRadioButton *>("modeNamed")->setChecked(true);
    auto *list = page.findChild<QListWidget *>("namesList");
    list->clear();
    list->addItems({ "Code", "Web", "Docs" });
    page.findChild<QSpinBox *>("popupTime")->setValue(0);
    page.onApply();
    page.onApply(); // idempotency

    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    Desktops reloaded;
    reloaded.activate();
    ok1(reloaded.findChild<QSpinBox *>("popupTime")->value() == 0);
    ok1(reloaded.findChild<QRadioButton *>("modeNamed")->isChecked());
    auto *reloadedList = reloaded.findChild<QListWidget *>("namesList");
    ok1(reloadedList->count() == 3);
    ok1(reloadedList->item(0)->text() == "Code");
    ok1(reloadedList->item(1)->text() == "Web");
    ok1(reloadedList->item(2)->text() == "Docs");

    // Switch back to numbered
    reloaded.findChild<QRadioButton *>("modeNumbered")->setChecked(true);
    reloaded.findChild<QSpinBox *>("workspaceNumber")->setValue(6);
    reloaded.findChild<QLineEdit *>("workspacePrefix")->setText("Desk");
    reloaded.onApply();
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    DesktopsConfig finalCfg = loadDesktopsConfig();
    ok1(!finalCfg.useNames && finalCfg.number == 6 && finalCfg.prefix == "Desk"
        && finalCfg.popupTime == 0);
    xml_finish();

    unlink(filename);
    return exit_status();
}
