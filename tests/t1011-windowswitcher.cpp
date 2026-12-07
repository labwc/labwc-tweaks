// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QTableWidget>
#include <fstream>
#include <unistd.h>
#include "tap.h"
#include "windowswitcher-config.h"
#include "windowswitcher.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1011-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <windowSwitcher preview=\"no\" outlines=\"yes\" allWorkspaces=\"yes\" unshade=\"no\">\n"
                "    <osd show=\"yes\" style=\"thumbnail\" output=\"focused\" thumbnailLabelFormat=\"%t\"/>\n"
                "    <fields>\n"
                "      <field content=\"icon\" width=\"10%\"/>\n"
                "      <field content=\"title\" width=\"90%\"/>\n"
                "    </fields>\n"
                "  </windowSwitcher>\n"
                "</labwc_config>\n";
    }

    plan(18);

    ok1(xml_init(filename));
    WindowSwitcher page;
    page.activate();

    ok1(!page.findChild<QCheckBox *>("preview")->isChecked());
    ok1(page.findChild<QCheckBox *>("outlines")->isChecked());
    ok1(page.findChild<QCheckBox *>("allWorkspaces")->isChecked());
    ok1(!page.findChild<QCheckBox *>("unshade")->isChecked());
    ok1(page.findChild<QCheckBox *>("osdShow")->isChecked());
    ok1(page.findChild<QComboBox *>("osdStyle")->currentData().toString() == "thumbnail");
    ok1(page.findChild<QComboBox *>("osdOutput")->currentData().toString() == "focused");
    ok1(page.findChild<QLineEdit *>("thumbnailLabelFormat")->text() == "%t");
    auto *table = page.findChild<QTableWidget *>("fieldsTable");
    ok1(table->rowCount() == 2);
    ok1(table->item(0, 0)->text() == "icon" && table->item(0, 1)->text() == "10%");

    // Modify and apply twice (idempotent)
    page.findChild<QCheckBox *>("preview")->setChecked(true);
    page.findChild<QComboBox *>("osdStyle")->setCurrentIndex(0); // classic
    page.findChild<QLineEdit *>("thumbnailLabelFormat")->setText("%T");
    page.onApply();
    page.onApply();
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    WindowSwitcherConfig cfg = loadWindowSwitcherConfig();
    ok1(cfg.preview && cfg.outlines && cfg.allWorkspaces && !cfg.unshade);
    ok1(cfg.osdShow && cfg.osdStyle == "classic" && cfg.osdOutput == "focused"
        && cfg.thumbnailLabelFormat == "%T");
    ok1(cfg.fields.size() == 2);
    ok1(cfg.fields[0].content == "icon" && cfg.fields[1].content == "title");

    // Also test saving fields via config struct
    cfg.fields.append({ "custom", "100%", "%t" });
    cfg.dirty = true;
    saveWindowSwitcherConfig(cfg);
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    WindowSwitcherConfig cfg2 = loadWindowSwitcherConfig();
    ok1(cfg2.fields.size() == 3 && cfg2.fields[2].content == "custom"
        && cfg2.fields[2].format == "%t");
    xml_finish();

    unlink(filename);
    return exit_status();
}
