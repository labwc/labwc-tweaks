// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <fstream>
#include <memory>
#include <unistd.h>
#include <vector>
#include "appearance.h"
#include "settings.h"
#include "tap.h"
#include "theme-config.h"
#include "xml.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1008-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <theme>\n"
                "    <fallbackAppIcon>labwc</fallbackAppIcon>\n"
                "    <titlebar>\n"
                "      <layout>close,max,iconify:icon</layout>\n"
                "      <showTitle>no</showTitle>\n"
                "    </titlebar>\n"
                "    <keepBorder>no</keepBorder>\n"
                "    <font place=\"ActiveWindow\">\n"
                "      <name>Inter</name>\n"
                "      <size>11</size>\n"
                "      <slant>normal</slant>\n"
                "      <weight>bold</weight>\n"
                "    </font>\n"
                "    <font place=\"MenuItem\" name=\"Mono\" size=\"10\" slant=\"italic\" weight=\"normal\"/>\n"
                "  </theme>\n"
                "</labwc_config>\n";
    }

    plan(18);

    std::vector<std::shared_ptr<Setting>> settings;
    settingsInit(&settings);
    ok1(xml_init(filename));

    Appearance page;
    page.activate();

    auto *fallback = page.findChild<QLineEdit *>("fallbackAppIcon");
    auto *layoutCombo = page.findChild<QComboBox *>("titlebarLayout");
    auto *showTitle = page.findChild<QCheckBox *>("showTitle");
    auto *keepBorder = page.findChild<QCheckBox *>("keepBorder");

    ok1(fallback && fallback->text() == "labwc");
    ok1(layoutCombo && layoutCombo->currentText() == "close,max,iconify:icon");
    ok1(showTitle && !showTitle->isChecked());
    ok1(keepBorder && !keepBorder->isChecked());

    QVector<ThemeFontConfig> fonts = loadThemeFonts();
    ok1(fonts.size() == 5);
    ok1(fonts[0].defined && fonts[0].name == "Inter" && fonts[0].size == 11
        && fonts[0].weight == "bold");
    ok1(fonts[3].defined && fonts[3].name == "Mono" && fonts[3].size == 10
        && fonts[3].slant == "italic");
    ok1(!fonts[1].defined && !fonts[2].defined && !fonts[4].defined);

    // Edit UI controls & font configs
    fallback->setText("application-x-executable");
    layoutCombo->setCurrentText("menu:iconify,max,close");
    showTitle->setChecked(true);
    keepBorder->setChecked(true);
    page.onApply();

    // Update font 1 (InActiveWindow), leave font 0 untouched, undefine font 3
    fonts[1].name = "Noto Sans";
    fonts[1].size = 12;
    fonts[1].weight = "normal";
    fonts[1].slant = "normal";
    fonts[1].defined = true;
    fonts[1].dirty = true;
    fonts[3].defined = false;
    fonts[3].dirty = true;
    saveThemeFonts(fonts);
    saveThemeFonts(fonts); // verify idempotency

    xml_save();
    xml_finish();

    // Reload and assert persisted values
    settings.clear();
    settingsInit(&settings);
    ok1(xml_init(filename));

    Appearance reloadedPage;
    reloadedPage.activate();
    ok1(reloadedPage.findChild<QLineEdit *>("fallbackAppIcon")->text()
        == "application-x-executable");
    ok1(reloadedPage.findChild<QComboBox *>("titlebarLayout")->currentText()
        == "menu:iconify,max,close");
    ok1(reloadedPage.findChild<QCheckBox *>("showTitle")->isChecked());
    ok1(reloadedPage.findChild<QCheckBox *>("keepBorder")->isChecked());

    QVector<ThemeFontConfig> reloadedFonts = loadThemeFonts();
    ok1(reloadedFonts[0].defined && reloadedFonts[0].name == "Inter" && reloadedFonts[0].size == 11);
    ok1(reloadedFonts[1].defined && reloadedFonts[1].name == "Noto Sans"
        && reloadedFonts[1].size == 12);
    ok1(!reloadedFonts[3].defined);
    ok1(!reloadedFonts[2].defined && !reloadedFonts[4].defined);

    xml_finish();
    unlink(filename);
    return exit_status();
}
