// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include "mousebind.h"
#include "mousebinds.h"
#include "tap.h"
#include "xml.h"

static std::string readFile(const char *path)
{
    std::ifstream in(path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    char filename[] = "/tmp/t1014-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <mouse>\n"
                "    <doubleClickTime>500</doubleClickTime>\n"
                "    <!-- keep mouse comment -->\n"
                "    <context name=\"Frame\">\n"
                "      <mousebind button=\"W-Left\" action=\"Press\">\n"
                "        <action name=\"Focus\"/>\n"
                "        <action name=\"Raise\"/>\n"
                "      </mousebind>\n"
                "    </context>\n"
                "    <context name=\"Title\">\n"
                "      <mousebind button=\"Left\" action=\"DoubleClick\">\n"
                "        <action name=\"ToggleMaximize\"/>\n"
                "      </mousebind>\n"
                "    </context>\n"
                "    <context name=\"Root\">\n"
                "      <mousebind direction=\"Up\" action=\"Scroll\">\n"
                "        <action name=\"GoToDesktop\" to=\"left\" wrap=\"yes\"/>\n"
                "      </mousebind>\n"
                "    </context>\n"
                "  </mouse>\n"
                "</labwc_config>\n";
    }

    plan(22);

    ok1(xml_init(filename));
    Mousebinds page;
    page.activate();

    ok1(page.findChild<QSpinBox *>("doubleClickTime")->value() == 500);
    ok1(!page.findChild<QCheckBox *>("defaultMousebinds")->isChecked());
    auto *table = page.findChild<QTableWidget *>("mousebindsTable");
    ok1(table->rowCount() == 3);
    ok1(table->item(0, 0)->text() == "Frame" && table->item(0, 1)->text() == "W-Left");
    ok1(table->item(1, 0)->text() == "Title" && table->item(1, 3)->text() == "ToggleMaximize");
    ok1(table->item(2, 0)->text() == "Root" && table->item(2, 2)->text() == "Scroll");

    // Change doubleClickTime and enable <default />
    page.findChild<QSpinBox *>("doubleClickTime")->setValue(350);
    page.findChild<QCheckBox *>("defaultMousebinds")->setChecked(true);
    page.onApply();
    page.onApply();
    xml_save();
    xml_finish();

    const std::string saved1 = readFile(filename);
    ok1(saved1.find("keep mouse comment") != std::string::npos);

    ok1(xml_init(filename));
    MousebindsConfig cfg = loadMousebinds();
    ok1(cfg.hasDefault && cfg.doubleClickTime == 350);
    ok1(cfg.entries.size() == 3);
    ok1(cfg.entries[0].isComplex && cfg.entries[0].actions.size() == 2);
    ok1(cfg.entries[2].triggerAttr == "direction" && cfg.entries[2].triggerValue == "Up");

    // Edit entry 1, add a new entry in Client context, remove entry 2
    cfg.entries[1].actions[0].name = "ToggleShade";
    cfg.entries[1].dirty = true;

    MousebindEntry added;
    added.context = "Client";
    added.triggerAttr = "button";
    added.triggerValue = "Right";
    added.actionType = "Press";
    KeybindAction focusAct;
    focusAct.name = "Focus";
    added.actions.append(focusAct);
    added.isNew = true;
    added.dirty = true;
    cfg.entries.append(added);

    QVector<void *> deleted;
    deleted.append(cfg.entries[2].xmlNodePtr);
    cfg.entries.removeAt(2);

    saveMousebinds(cfg, deleted);
    saveMousebinds(cfg, deleted); // idempotency
    xml_save();
    xml_finish();

    const std::string saved2 = readFile(filename);
    ok1(saved2.find("name=\"Root\"") == std::string::npos);

    ok1(xml_init(filename));
    MousebindsConfig reloaded = loadMousebinds();
    ok1(reloaded.entries.size() == 3);
    ok1(reloaded.entries[0].actions.size() == 2);
    ok1(reloaded.entries[1].actions[0].name == "ToggleShade");
    ok1(reloaded.entries[2].context == "Client" && reloaded.entries[2].triggerValue == "Right"
        && reloaded.entries[2].actions[0].name == "Focus");

    Mousebinds filteredPage;
    filteredPage.activate();
    auto *fTable = filteredPage.findChild<QTableWidget *>("mousebindsTable");
    auto *fSearch = filteredPage.findChild<QLineEdit *>("searchEdit");
    auto *fEditBtn = filteredPage.findChild<QPushButton *>("editButton");
    auto *fRemoveBtn = filteredPage.findChild<QPushButton *>("removeButton");
    fTable->selectRow(0);
    ok1(fTable->currentRow() == 0 && fEditBtn->isEnabled());
    fSearch->setText("Client");
    ok1(fTable->isRowHidden(0) && fTable->currentRow() < 0);
    ok1(!fEditBtn->isEnabled() && !fRemoveBtn->isEnabled());
    xml_finish();

    unlink(filename);
    return exit_status();
}
