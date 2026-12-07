// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QPushButton>
#include <QTableWidget>
#include <fstream>
#include <unistd.h>
#include "regions-config.h"
#include "regions.h"
#include "tap.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1012-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <regions>\n"
                "    <region name=\"left\" x=\"0%\" y=\"0%\" width=\"50%\" height=\"100%\"/>\n"
                "  </regions>\n"
                "  <margin top=\"10\" bottom=\"0\" left=\"5\" right=\"5\" output=\"HDMI-A-1\"/>\n"
                "</labwc_config>\n";
    }

    plan(12);

    ok1(xml_init(filename));
    Regions page;
    page.activate();

    auto *regionsTable = page.findChild<QTableWidget *>("regionsTable");
    auto *marginsTable = page.findChild<QTableWidget *>("marginsTable");
    ok1(regionsTable->rowCount() == 1);
    ok1(regionsTable->item(0, 0)->text() == "left" && regionsTable->item(0, 3)->text() == "50%");
    ok1(marginsTable->rowCount() == 1);
    ok1(marginsTable->item(0, 0)->text() == "HDMI-A-1" && marginsTable->item(0, 1)->text() == "10");

    // Click Load 3x3 Presets button
    page.findChild<QPushButton *>("loadPresetsButton")->click();
    ok1(regionsTable->rowCount() == 9);
    page.onApply();
    page.onApply(); // idempotency
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    RegionsMarginsConfig cfg = loadRegionsMarginsConfig();
    ok1(cfg.regions.size() == 9);
    ok1(cfg.regions[0].name == "top-left" && cfg.regions[8].name == "bottom-right");
    ok1(cfg.margins.size() == 1 && cfg.margins[0].output == "HDMI-A-1" && cfg.margins[0].top == 10);

    // Modify margins via struct and save
    cfg.margins.append({ 20, 20, 0, 0, "" });
    cfg.marginsDirty = true;
    saveRegionsMarginsConfig(cfg);
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    RegionsMarginsConfig cfg2 = loadRegionsMarginsConfig();
    ok1(cfg2.margins.size() == 2 && cfg2.margins[1].top == 20 && cfg2.margins[1].output.isEmpty());
    xml_finish();

    unlink(filename);
    return exit_status();
}
