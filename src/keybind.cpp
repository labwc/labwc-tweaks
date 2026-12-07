// SPDX-License-Identifier: GPL-2.0-only
#include "keybind.h"
#include <QCoreApplication>
#include <QStringList>
#include <cstring>
#include <libxml/tree.h>
#include <strings.h>
#include "xml.h"

static bool isElementNamed(xmlNode *node, const char *name)
{
    return node && node->type == XML_ELEMENT_NODE && node->name
            && !strcasecmp(reinterpret_cast<const char *>(node->name), name);
}

static xmlNode *findChildElement(xmlNode *parent, const char *name)
{
    if (!parent) {
        return nullptr;
    }
    for (xmlNode *child = parent->children; child; child = child->next) {
        if (isElementNamed(child, name)) {
            return child;
        }
    }
    return nullptr;
}

static bool hasElementChildren(xmlNode *node)
{
    if (!node) {
        return false;
    }
    for (xmlNode *child = node->children; child; child = child->next) {
        if (child->type == XML_ELEMENT_NODE) {
            return true;
        }
    }
    return false;
}

static QString xmlContentToQString(xmlNode *node)
{
    if (!node) {
        return QString();
    }
    xmlChar *raw = xmlNodeGetContent(node);
    if (!raw) {
        return QString();
    }
    QString text = QString::fromUtf8(reinterpret_cast<const char *>(raw)).trimmed();
    xmlFree(raw);
    return text;
}

static void removeAttrCaseInsensitive(xmlNode *node, const char *attrName)
{
    if (!node) {
        return;
    }
    for (xmlAttr *attr = node->properties; attr;) {
        xmlAttr *next = attr->next;
        if (attr->name && !strcasecmp(reinterpret_cast<const char *>(attr->name), attrName)) {
            xmlRemoveProp(attr);
        }
        attr = next;
    }
}

static void setAttrInPlace(xmlNode *node, const char *attrName, const char *value)
{
    if (!node) {
        return;
    }
    for (xmlAttr *attr = node->properties; attr;) {
        xmlAttr *next = attr->next;
        if (attr->name) {
            const char *existing = reinterpret_cast<const char *>(attr->name);
            if (!strcasecmp(existing, attrName) && std::strcmp(existing, attrName) != 0) {
                xmlRemoveProp(attr);
            }
        }
        attr = next;
    }
    xmlSetProp(node, BAD_CAST attrName, BAD_CAST value);
}

static void removeChildElementsNamed(xmlNode *parent, const char *name)
{
    if (!parent) {
        return;
    }
    for (xmlNode *child = parent->children; child;) {
        xmlNode *next = child->next;
        if (isElementNamed(child, name)) {
            xmlUnlinkNode(child);
            xmlFreeNode(child);
        }
        child = next;
    }
}

static void populateActionXml(xmlNode *keybindNode, const KeybindAction &action)
{
    xmlNode *actionNode = xmlNewChild(keybindNode, nullptr, BAD_CAST "action", nullptr);
    xmlSetProp(actionNode, BAD_CAST "name", BAD_CAST action.name.toUtf8().constData());
    for (const auto &param : action.params) {
        if (param.first.isEmpty()) {
            continue;
        }
        xmlSetProp(actionNode, BAD_CAST param.first.toUtf8().constData(),
                   BAD_CAST param.second.toUtf8().constData());
    }
}

QString KeybindAction::paramValue(const QString &key) const
{
    for (const auto &param : params) {
        if (!param.first.compare(key, Qt::CaseInsensitive)) {
            return param.second;
        }
    }
    if (!name.compare(QStringLiteral("Execute"), Qt::CaseInsensitive)
        && !key.compare(QStringLiteral("command"), Qt::CaseInsensitive)) {
        for (const auto &param : params) {
            if (!param.first.compare(QStringLiteral("execute"), Qt::CaseInsensitive)) {
                return param.second;
            }
        }
    }
    return QString();
}

void KeybindAction::setParam(const QString &key, const QString &value)
{
    for (auto &param : params) {
        if (!param.first.compare(key, Qt::CaseInsensitive)) {
            param.second = value;
            return;
        }
    }
    params.append({ key, value });
}

QString KeybindEntry::extraAttrValue(const QString &name) const
{
    for (const auto &attr : extraAttrs) {
        if (!attr.first.compare(name, Qt::CaseInsensitive)) {
            return attr.second;
        }
    }
    return QString();
}

void KeybindEntry::setExtraAttr(const QString &name, const QString &value)
{
    for (auto &attr : extraAttrs) {
        if (!attr.first.compare(name, Qt::CaseInsensitive)) {
            attr.first = name;
            attr.second = value;
            return;
        }
    }
    extraAttrs.append({ name, value });
}

void KeybindEntry::removeExtraAttr(const QString &name)
{
    extraAttrs.removeIf([&name](const QPair<QString, QString> &attr) {
        return !attr.first.compare(name, Qt::CaseInsensitive);
    });
}

KeybindConfig loadKeybinds()
{
    KeybindConfig config;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return config;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *keyboardNode = findChildElement(root, "keyboard");
    if (!keyboardNode) {
        return config;
    }

    for (xmlNode *node = keyboardNode->children; node; node = node->next) {
        if (node->type != XML_ELEMENT_NODE || !node->name) {
            continue;
        }
        if (isElementNamed(node, "default")) {
            config.hasDefault = true;
            continue;
        }
        if (!isElementNamed(node, "keybind")) {
            continue;
        }

        KeybindEntry entry;
        entry.xmlNodePtr = node;

        for (xmlAttr *attr = node->properties; attr; attr = attr->next) {
            if (!attr->name) {
                continue;
            }
            const QString attrName = QString::fromUtf8(reinterpret_cast<const char *>(attr->name));
            xmlChar *rawVal = xmlGetProp(node, attr->name);
            const QString attrVal = rawVal
                    ? QString::fromUtf8(reinterpret_cast<const char *>(rawVal))
                    : QString();
            if (rawVal) {
                xmlFree(rawVal);
            }
            if (!attrName.compare(QStringLiteral("key"), Qt::CaseInsensitive)) {
                entry.key = attrVal;
            } else {
                entry.extraAttrs.append({ attrName, attrVal });
            }
        }

        for (xmlNode *child = node->children; child; child = child->next) {
            if (child->type != XML_ELEMENT_NODE || !child->name) {
                continue;
            }
            if (isElementNamed(child, "key") && entry.key.isEmpty()) {
                entry.key = xmlContentToQString(child);
                continue;
            }
            if (!isElementNamed(child, "action")) {
                continue;
            }

            KeybindAction action;
            for (xmlAttr *attr = child->properties; attr; attr = attr->next) {
                if (!attr->name) {
                    continue;
                }
                const QString attrName =
                        QString::fromUtf8(reinterpret_cast<const char *>(attr->name));
                xmlChar *rawVal = xmlGetProp(child, attr->name);
                const QString attrVal = rawVal
                        ? QString::fromUtf8(reinterpret_cast<const char *>(rawVal))
                        : QString();
                if (rawVal) {
                    xmlFree(rawVal);
                }
                if (!attrName.compare(QStringLiteral("name"), Qt::CaseInsensitive)) {
                    action.name = attrVal;
                } else {
                    action.params.append({ attrName, attrVal });
                }
            }

            for (xmlNode *actionChild = child->children; actionChild;
                 actionChild = actionChild->next) {
                if (actionChild->type != XML_ELEMENT_NODE || !actionChild->name) {
                    continue;
                }
                if (hasElementChildren(actionChild)) {
                    action.hasNestedChildren = true;
                    continue;
                }
                const QString childName = QString::fromUtf8(
                        reinterpret_cast<const char *>(actionChild->name));
                const QString childVal = xmlContentToQString(actionChild);
                if (!childName.compare(QStringLiteral("name"), Qt::CaseInsensitive)
                    && action.name.isEmpty()) {
                    action.name = childVal;
                } else {
                    action.params.append({ childName, childVal });
                }
            }

            entry.actions.append(action);
        }

        entry.isComplex = (entry.actions.size() != 1) || entry.actions[0].hasNestedChildren;
        config.entries.append(entry);
    }

    return config;
}

void saveKeybinds(KeybindConfig &config, QVector<void *> &deletedNodes)
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }

    for (void *ptr : deletedNodes) {
        if (!ptr) {
            continue;
        }
        xmlNode *node = static_cast<xmlNode *>(ptr);
        xmlUnlinkNode(node);
        xmlFreeNode(node);
    }
    deletedNodes.clear();

    xmlNode *keyboardNode = findChildElement(root, "keyboard");
    bool needKeyboard = config.defaultDirty && config.hasDefault;
    if (!needKeyboard) {
        for (const auto &entry : config.entries) {
            if (entry.isNew) {
                needKeyboard = true;
                break;
            }
        }
    }
    if (!keyboardNode && needKeyboard) {
        keyboardNode = xmlNewChild(root, nullptr, BAD_CAST "keyboard", nullptr);
    }
    if (!keyboardNode) {
        config.defaultDirty = false;
        return;
    }

    if (config.defaultDirty) {
        removeChildElementsNamed(keyboardNode, "default");
        if (config.hasDefault) {
            xmlNode *defNode = xmlNewNode(nullptr, BAD_CAST "default");
            if (keyboardNode->children) {
                xmlAddPrevSibling(keyboardNode->children, defNode);
            } else {
                xmlAddChild(keyboardNode, defNode);
            }
        }
        config.defaultDirty = false;
    }

    for (auto &entry : config.entries) {
        if (!entry.dirty && !entry.isNew) {
            continue;
        }

        if (entry.isNew) {
            xmlNode *kb = xmlNewChild(keyboardNode, nullptr, BAD_CAST "keybind", nullptr);
            xmlSetProp(kb, BAD_CAST "key", BAD_CAST entry.key.toUtf8().constData());
            for (const auto &attr : entry.extraAttrs) {
                xmlSetProp(kb, BAD_CAST attr.first.toUtf8().constData(),
                           BAD_CAST attr.second.toUtf8().constData());
            }
            for (const auto &action : entry.actions) {
                populateActionXml(kb, action);
            }
            entry.xmlNodePtr = kb;
            entry.isNew = false;
            entry.dirty = false;
        } else if (entry.dirty && entry.xmlNodePtr) {
            xmlNode *kb = static_cast<xmlNode *>(entry.xmlNodePtr);
            setAttrInPlace(kb, "key", entry.key.toUtf8().constData());
            const QString onRel = entry.extraAttrValue(QStringLiteral("onRelease"));
            if (!onRel.isEmpty()) {
                setAttrInPlace(kb, "onRelease", onRel.toUtf8().constData());
            } else {
                removeAttrCaseInsensitive(kb, "onRelease");
            }
            if (!entry.isComplex) {
                removeChildElementsNamed(kb, "key");
                removeChildElementsNamed(kb, "action");
                for (const auto &action : entry.actions) {
                    populateActionXml(kb, action);
                }
            }
            entry.dirty = false;
        }
    }
}

QString formatActionName(const KeybindEntry &entry)
{
    if (entry.actions.isEmpty()) {
        return QString();
    }
    if (entry.actions.size() > 1) {
        return QCoreApplication::translate("Keybind", "Multiple actions (%1)")
                .arg(entry.actions.size());
    }
    return entry.actions[0].name;
}

QString formatActionDetails(const KeybindEntry &entry)
{
    if (entry.actions.isEmpty()) {
        return QString();
    }
    if (entry.actions.size() > 1) {
        QStringList names;
        for (const auto &action : entry.actions) {
            names.append(action.name);
        }
        return names.join(QStringLiteral(", "));
    }

    const KeybindAction &action = entry.actions[0];
    if (!action.name.compare(QStringLiteral("Execute"), Qt::CaseInsensitive)) {
        return action.paramValue(QStringLiteral("command"));
    }

    QStringList parts;
    for (const auto &param : action.params) {
        parts.append(QStringLiteral("%1=%2").arg(param.first, param.second));
    }
    if (action.hasNestedChildren) {
        parts.append(QCoreApplication::translate("Keybind", "(nested)"));
    }
    return parts.join(QStringLiteral(", "));
}

static bool isStandaloneModifier(int qtKey)
{
    switch (qtKey) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Meta:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_Hyper_L:
    case Qt::Key_Hyper_R:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
    case Qt::Key_unknown:
    case 0:
        return true;
    default:
        return false;
    }
}

static QString qtKeyName(int qtKey, quint32 nativeVirtualKey)
{
    if (qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z) {
        return QString(QChar('a' + (qtKey - Qt::Key_A)));
    }
    if (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9) {
        return QString(QChar('0' + (qtKey - Qt::Key_0)));
    }
    if (qtKey >= Qt::Key_F1 && qtKey <= Qt::Key_F35) {
        return QStringLiteral("F%1").arg(1 + (qtKey - Qt::Key_F1));
    }

    switch (qtKey) {
    case Qt::Key_Return:
        return QStringLiteral("Return");
    case Qt::Key_Enter:
        return QStringLiteral("KP_Enter");
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        return QStringLiteral("Tab");
    case Qt::Key_Space:
        return QStringLiteral("space");
    case Qt::Key_Escape:
        return QStringLiteral("Escape");
    case Qt::Key_Backspace:
        return QStringLiteral("BackSpace");
    case Qt::Key_Delete:
        return QStringLiteral("Delete");
    case Qt::Key_Insert:
        return QStringLiteral("Insert");
    case Qt::Key_Home:
        return QStringLiteral("Home");
    case Qt::Key_End:
        return QStringLiteral("End");
    case Qt::Key_PageUp:
        return QStringLiteral("Page_Up");
    case Qt::Key_PageDown:
        return QStringLiteral("Page_Down");
    case Qt::Key_Left:
        return QStringLiteral("Left");
    case Qt::Key_Right:
        return QStringLiteral("Right");
    case Qt::Key_Up:
        return QStringLiteral("Up");
    case Qt::Key_Down:
        return QStringLiteral("Down");
    case Qt::Key_Print:
        return QStringLiteral("Print");
    case Qt::Key_Pause:
        return QStringLiteral("Pause");
    case Qt::Key_Menu:
        return QStringLiteral("Menu");
    case Qt::Key_Minus:
        return QStringLiteral("minus");
    case Qt::Key_Equal:
        return QStringLiteral("equal");
    case Qt::Key_BracketLeft:
        return QStringLiteral("bracketleft");
    case Qt::Key_BracketRight:
        return QStringLiteral("bracketright");
    case Qt::Key_Backslash:
        return QStringLiteral("backslash");
    case Qt::Key_Semicolon:
        return QStringLiteral("semicolon");
    case Qt::Key_Apostrophe:
        return QStringLiteral("apostrophe");
    case Qt::Key_QuoteLeft:
        return QStringLiteral("grave");
    case Qt::Key_Comma:
        return QStringLiteral("comma");
    case Qt::Key_Period:
        return QStringLiteral("period");
    case Qt::Key_Slash:
        return QStringLiteral("slash");
    case Qt::Key_Plus:
        return QStringLiteral("plus");
    case Qt::Key_Underscore:
        return QStringLiteral("underscore");
    case Qt::Key_VolumeUp:
        return QStringLiteral("XF86AudioRaiseVolume");
    case Qt::Key_VolumeDown:
        return QStringLiteral("XF86AudioLowerVolume");
    case Qt::Key_VolumeMute:
        return QStringLiteral("XF86AudioMute");
    case Qt::Key_MonBrightnessUp:
        return QStringLiteral("XF86MonBrightnessUp");
    case Qt::Key_MonBrightnessDown:
        return QStringLiteral("XF86MonBrightnessDown");
    case Qt::Key_MediaPlay:
    case Qt::Key_MediaTogglePlayPause:
        return QStringLiteral("XF86AudioPlay");
    case Qt::Key_MediaStop:
        return QStringLiteral("XF86AudioStop");
    case Qt::Key_MediaPrevious:
        return QStringLiteral("XF86AudioPrev");
    case Qt::Key_MediaNext:
        return QStringLiteral("XF86AudioNext");
    case Qt::Key_PowerOff:
        return QStringLiteral("XF86PowerOff");
    default:
        break;
    }

    Q_UNUSED(nativeVirtualKey);
    return QString();
}

QString qtKeyToLabwcKey(Qt::KeyboardModifiers mods, int qtKey, quint32 nativeVirtualKey)
{
    if (isStandaloneModifier(qtKey)) {
        return QString();
    }

    if (qtKey == Qt::Key_Backtab) {
        mods |= Qt::ShiftModifier;
    }

    const QString keySym = qtKeyName(qtKey, nativeVirtualKey);
    if (keySym.isEmpty()) {
        return QString();
    }

    QStringList parts;
    if (mods.testFlag(Qt::MetaModifier)) {
        parts.append(QStringLiteral("W"));
    }
    if (mods.testFlag(Qt::ControlModifier)) {
        parts.append(QStringLiteral("C"));
    }
    if (mods.testFlag(Qt::AltModifier)) {
        parts.append(QStringLiteral("A"));
    }
    if (mods.testFlag(Qt::ShiftModifier)) {
        parts.append(QStringLiteral("S"));
    }
    parts.append(keySym);
    return parts.join(QStringLiteral("-"));
}

static bool isValidModifierToken(const QString &token)
{
    if (token.size() != 1) {
        return false;
    }
    const QChar c = token[0].toUpper();
    return c == 'S' || c == 'C' || c == 'A' || c == 'W' || c == 'M' || c == 'H' || c == '5';
}

bool isValidLabwcKey(const QString &key)
{
    const QString trimmed = key.trimmed();
    if (trimmed.isEmpty()) {
        return false;
    }

    const QStringList chords = trimmed.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (chords.isEmpty()) {
        return false;
    }

    for (const QString &chord : chords) {
        const QStringList parts = chord.split(QLatin1Char('-'));
        if (parts.isEmpty() || parts.last().isEmpty()) {
            return false;
        }
        for (int i = 0; i < parts.size() - 1; ++i) {
            if (!isValidModifierToken(parts[i])) {
                return false;
            }
        }
    }
    return true;
}
