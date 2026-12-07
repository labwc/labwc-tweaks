// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include "tap.h"
#include "windowrule.h"
#include "windowrules.h"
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

    char filename[] = "/tmp/t1013-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <windowRules>\n"
                "    <!-- keep rule comment -->\n"
                "    <windowRule identifier=\"lxqt-panel\" matchOnce=\"true\">\n"
                "      <skipTaskbar>yes</skipTaskbar>\n"
                "      <action name=\"MoveTo\" x=\"0\" y=\"0\"/>\n"
                "      <action name=\"ToggleAlwaysOnTop\"/>\n"
                "    </windowRule>\n"
                "    <windowRule identifier=\"foo\" serverDecoration=\"yes\"/>\n"
                "  </windowRules>\n"
                "</labwc_config>\n";
    }

    plan(18);

    ok1(xml_init(filename));
    QVector<WindowRuleEntry> rules = loadWindowRules();
    ok1(rules.size() == 2);
    ok1(rules[0].identifier == "lxqt-panel" && rules[0].matchOnce);
    ok1(rules[0].propertyValue("skipTaskbar") == "yes");
    ok1(rules[0].actions.size() == 2 && rules[0].actions[0].name == "MoveTo");
    ok1(rules[1].identifier == "foo" && rules[1].propertyValue("serverDecoration") == "yes");

    // Edit rule 1, leave rule 0 untouched, add rule 2
    rules[1].setProperty("serverDecoration", "no");
    rules[1].setProperty("skipWindowSwitcher", "yes");
    rules[1].dirty = true;

    WindowRuleEntry added;
    added.identifier = "foot";
    added.setProperty("allowTearing", "yes");
    KeybindAction maxAction;
    maxAction.name = "Maximize";
    added.actions.append(maxAction);
    added.isNew = true;
    added.dirty = true;
    rules.append(added);

    QVector<void *> deleted;
    saveWindowRules(rules, deleted);
    saveWindowRules(rules, deleted); // idempotency
    xml_save();
    xml_finish();

    const std::string saved = readFile(filename);
    ok1(saved.find("keep rule comment") != std::string::npos);

    ok1(xml_init(filename));
    QVector<WindowRuleEntry> reloaded = loadWindowRules();
    ok1(reloaded.size() == 3);
    ok1(reloaded[0].identifier == "lxqt-panel" && reloaded[0].actions.size() == 2);
    ok1(reloaded[1].propertyValue("serverDecoration") == "no"
        && reloaded[1].propertyValue("skipWindowSwitcher") == "yes");
    ok1(reloaded[2].identifier == "foot" && reloaded[2].propertyValue("allowTearing") == "yes"
        && reloaded[2].actions.size() == 1 && reloaded[2].actions[0].name == "Maximize");

    // Delete rule 1 and save
    deleted.append(reloaded[1].xmlNodePtr);
    reloaded.removeAt(1);
    saveWindowRules(reloaded, deleted);
    xml_save();
    xml_finish();

    ok1(xml_init(filename));
    QVector<WindowRuleEntry> afterDelete = loadWindowRules();
    ok1(afterDelete.size() == 2);
    ok1(afterDelete[0].identifier == "lxqt-panel" && afterDelete[1].identifier == "foot");

    WindowRules page;
    page.activate();
    auto *table = page.findChild<QTableWidget *>("rulesTable");
    auto *search = page.findChild<QLineEdit *>("searchEdit");
    auto *editBtn = page.findChild<QPushButton *>("editButton");
    auto *removeBtn = page.findChild<QPushButton *>("removeButton");
    table->selectRow(0);
    ok1(table->currentRow() == 0 && editBtn->isEnabled());
    search->setText("foot");
    ok1(table->isRowHidden(0) && table->currentRow() < 0);
    ok1(!editBtn->isEnabled() && !removeBtn->isEnabled());
    xml_finish();

    unlink(filename);
    return exit_status();
}
