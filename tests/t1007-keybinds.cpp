// SPDX-License-Identifier: GPL-2.0-only
#include <QApplication>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>
#include "keybind.h"
#include "keybindmodel.h"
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

    char filename[] = "/tmp/t1007-XXXXXX";
    int fd = mkstemp(filename);
    if (fd < 0) {
        return EXIT_FAILURE;
    }
    close(fd);

    {
        std::ofstream file(filename);
        file << "<labwc_config>\n"
                "  <keyboard>\n"
                "    <repeatRate>25</repeatRate>\n"
                "    <repeatDelay>600</repeatDelay>\n"
                "    <!-- keep this comment -->\n"
                "    <keybind key=\"W-Return\">\n"
                "      <action name=\"Execute\" command=\"foot\"/>\n"
                "    </keybind>\n"
                "    <keybind key=\"XF86PowerOff\">\n"
                "      <action name=\"Execute\">\n"
                "        <command>lxqt-leave</command>\n"
                "      </action>\n"
                "    </keybind>\n"
                "    <keybind key=\"Super_L\" onRelease=\"yes\">\n"
                "      <action name=\"Execute\" command=\"lxqt-runner\"/>\n"
                "    </keybind>\n"
                "    <keybind key=\"W-x\">\n"
                "      <action name=\"Focus\"/>\n"
                "      <action name=\"Raise\"/>\n"
                "    </keybind>\n"
                "  </keyboard>\n"
                "</labwc_config>\n";
    }

    plan(36);

    ok1(xml_init(filename));

    KeybindModel model;
    model.load();

    ok1(model.rowCount() == 4);
    ok1(!model.hasDefault());

    // Entry 0: attribute-based Execute
    ok1(model.entryAt(0).key == "W-Return");
    ok1(!model.entryAt(0).isComplex);
    ok1(model.entryAt(0).actions.size() == 1);
    ok1(model.entryAt(0).actions[0].paramValue("command") == "foot");

    // Entry 1: child-element-based Execute
    ok1(model.entryAt(1).key == "XF86PowerOff");
    ok1(model.entryAt(1).actions[0].paramValue("command") == "lxqt-leave");

    // Entry 2: keybind with extra attribute onRelease="yes"
    ok1(model.entryAt(2).key == "Super_L");
    ok1(model.entryAt(2).extraAttrValue("onRelease") == "yes");

    // Entry 3: complex multi-action keybind
    ok1(model.entryAt(3).key == "W-x");
    ok1(model.entryAt(3).isComplex);

    // Edit entry 0 (W-Return -> W-t, command=qterminal)
    KeybindEntry edited0 = model.entryAt(0);
    edited0.key = "W-t";
    edited0.actions[0].setParam("command", "qterminal");
    model.updateEntry(0, edited0);

    // Edit entry 2 (keep Super_L and onRelease="yes", update command=wofi)
    KeybindEntry editedSuper = model.entryAt(2);
    editedSuper.actions[0].setParam("command", "wofi");
    model.updateEntry(2, editedSuper);

    // Edit only key of complex entry 3 (W-x -> W-y)
    KeybindEntry edited3 = model.entryAt(3);
    edited3.key = "W-y";
    model.updateEntry(3, edited3);

    // Remove entry 1 (XF86PowerOff)
    model.removeEntry(1);

    // Add a new keybind
    KeybindEntry added;
    added.key = "A-F4";
    KeybindAction closeAction;
    closeAction.name = "Close";
    added.actions.append(closeAction);
    model.addEntry(added);

    // Toggle <default />
    model.setHasDefault(true);

    // Apply twice to verify idempotency (no duplicate nodes)
    model.apply();
    model.apply();

    xml_save();
    xml_finish();

    // Verify raw XML preserved siblings & comment and attribute order
    const std::string saved = readFile(filename);
    ok1(saved.find("keep this comment") != std::string::npos);
    ok1(saved.find("<keybind key=\"Super_L\" onRelease=\"yes\">") != std::string::npos);

    // Reload and verify persisted state
    ok1(xml_init(filename));
    ok1(xml_get_int("repeatRate.keyboard.labwc_config") == 25);
    ok1(xml_get_int("repeatDelay.keyboard.labwc_config") == 600);

    KeybindModel reloaded;
    reloaded.load();
    ok1(reloaded.hasDefault());
    ok1(reloaded.rowCount() == 4);
    ok1(reloaded.entryAt(0).key == "W-t"
        && reloaded.entryAt(0).actions[0].paramValue("command") == "qterminal");
    ok1(reloaded.entryAt(1).key == "Super_L"
        && reloaded.entryAt(1).extraAttrValue("onRelease") == "yes"
        && reloaded.entryAt(1).actions[0].paramValue("command") == "wofi");
    ok1(reloaded.entryAt(2).key == "W-y" && reloaded.entryAt(2).isComplex
        && reloaded.entryAt(2).actions.size() == 2
        && reloaded.entryAt(2).actions[0].name == "Focus"
        && reloaded.entryAt(2).actions[1].name == "Raise");
    ok1(reloaded.entryAt(3).key == "A-F4" && reloaded.entryAt(3).actions[0].name == "Close");

    // Remove onRelease attribute and verify it disappears from XML
    KeybindEntry withoutRelease = reloaded.entryAt(1);
    withoutRelease.removeExtraAttr("onRelease");
    reloaded.updateEntry(1, withoutRelease);
    reloaded.apply();
    xml_save();
    xml_finish();

    const std::string savedNoRelease = readFile(filename);
    ok1(savedNoRelease.find("<keybind key=\"Super_L\">") != std::string::npos);
    ok1(savedNoRelease.find("onRelease") == std::string::npos);

    // Key conversion tests
    ok1(qtKeyToLabwcKey(Qt::ControlModifier | Qt::ShiftModifier, Qt::Key_R) == "C-S-r");
    ok1(qtKeyToLabwcKey(Qt::MetaModifier, Qt::Key_Return) == "W-Return");
    ok1(qtKeyToLabwcKey(Qt::AltModifier, Qt::Key_F4) == "A-F4");
    ok1(qtKeyToLabwcKey(Qt::AltModifier, Qt::Key_Backtab) == "A-S-Tab");
    ok1(qtKeyToLabwcKey(Qt::ControlModifier | Qt::ShiftModifier, Qt::Key_Exclam) == "C-S-exclam");
    ok1(qtKeyToLabwcKey(Qt::MetaModifier | Qt::ShiftModifier, Qt::Key_Question)
        == "W-S-question");
    ok1(qtKeyToLabwcKey(Qt::MetaModifier | Qt::KeypadModifier, Qt::Key_7) == "W-KP_7");
    ok1(qtKeyToLabwcKey(Qt::ControlModifier, Qt::Key_Control).isEmpty());

    // Key validation tests
    ok1(isValidLabwcKey("W-Return") && isValidLabwcKey("C-S-r") && isValidLabwcKey("F12")
        && isValidLabwcKey("W-a W-b"));
    ok1(!isValidLabwcKey("") && !isValidLabwcKey("   ") && !isValidLabwcKey("W-")
        && !isValidLabwcKey("Z-a"));

    unlink(filename);
    return exit_status();
}
