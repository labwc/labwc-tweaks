// SPDX-License-Identifier: GPL-2.0-only
#include "mousebind.h"
#include <QCoreApplication>
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

const QStringList &mousebindContexts()
{
    static const QStringList list = {
        QStringLiteral("Frame"),     QStringLiteral("Border"),    QStringLiteral("TitleBar"),
        QStringLiteral("Title"),     QStringLiteral("Maximize"),  QStringLiteral("WindowMenu"),
        QStringLiteral("Icon"),      QStringLiteral("Shade"),     QStringLiteral("AllDesktops"),
        QStringLiteral("Iconify"),   QStringLiteral("Close"),     QStringLiteral("Client"),
        QStringLiteral("Root"),      QStringLiteral("Desktop"),   QStringLiteral("Top"),
        QStringLiteral("Bottom"),    QStringLiteral("Left"),      QStringLiteral("Right"),
        QStringLiteral("TLCorner"),  QStringLiteral("TRCorner"),  QStringLiteral("BLCorner"),
        QStringLiteral("BRCorner"),
    };
    return list;
}

static xmlNode *findContextNode(xmlNode *mouseNode, const QString &contextName)
{
    for (xmlNode *child = mouseNode->children; child; child = child->next) {
        if (isElementNamed(child, "context")) {
            if (!getAttrCaseInsensitive(child, "name").compare(contextName, Qt::CaseInsensitive)) {
                return child;
            }
        }
    }
    return nullptr;
}

static xmlNode *ensureContextNode(xmlNode *mouseNode, const QString &contextName)
{
    if (xmlNode *existing = findContextNode(mouseNode, contextName)) {
        return existing;
    }
    xmlNode *ctx = xmlNewChild(mouseNode, nullptr, BAD_CAST "context", nullptr);
    setAttrInPlace(ctx, "name", contextName.toUtf8().constData());
    return ctx;
}

static void populateMousebindActions(xmlNode *mbNode, const QVector<KeybindAction> &actions)
{
    removeChildElementsNamed(mbNode, "action");
    for (const KeybindAction &action : actions) {
        if (action.name.isEmpty()) {
            continue;
        }
        xmlNode *actionNode = xmlNewChild(mbNode, nullptr, BAD_CAST "action", nullptr);
        setAttrInPlace(actionNode, "name", action.name.toUtf8().constData());
        for (const auto &param : action.params) {
            if (!param.first.isEmpty()) {
                setAttrInPlace(actionNode, param.first.toUtf8().constData(),
                               param.second.toUtf8().constData());
            }
        }
    }
}

MousebindsConfig loadMousebinds()
{
    MousebindsConfig cfg;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return cfg;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *mouseNode = findChildElement(root, "mouse");
    if (!mouseNode) {
        return cfg;
    }

    for (xmlNode *node = mouseNode->children; node; node = node->next) {
        if (isElementNamed(node, "default")) {
            cfg.hasDefault = true;
            continue;
        }
        if (isElementNamed(node, "doubleClickTime")) {
            bool ok = false;
            const int val = nodeContent(node).toInt(&ok);
            if (ok && val >= 0) {
                cfg.doubleClickTime = val;
            }
            continue;
        }
        if (!isElementNamed(node, "context")) {
            continue;
        }

        const QString contextName = getAttrCaseInsensitive(node, "name");
        for (xmlNode *mb = node->children; mb; mb = mb->next) {
            if (!isElementNamed(mb, "mousebind")) {
                continue;
            }
            MousebindEntry entry;
            entry.context = contextName;
            entry.xmlNodePtr = mb;
            entry.actionType = getAttrCaseInsensitive(mb, "action");

            const QString dir = getAttrCaseInsensitive(mb, "direction");
            const QString btn = getAttrCaseInsensitive(mb, "button");
            if (!dir.isEmpty()) {
                entry.triggerAttr = QStringLiteral("direction");
                entry.triggerValue = dir;
            } else {
                entry.triggerAttr = QStringLiteral("button");
                entry.triggerValue = btn;
            }

            for (xmlNode *child = mb->children; child; child = child->next) {
                if (!isElementNamed(child, "action")) {
                    continue;
                }
                KeybindAction action;
                action.name = getAttrCaseInsensitive(child, "name");
                for (xmlAttr *attr = child->properties; attr; attr = attr->next) {
                    if (!attr->name) {
                        continue;
                    }
                    const QString attrName =
                            QString::fromUtf8(reinterpret_cast<const char *>(attr->name));
                    if (!attrName.compare(QStringLiteral("name"), Qt::CaseInsensitive)) {
                        continue;
                    }
                    action.params.append({ attrName, getAttrCaseInsensitive(child,
                            reinterpret_cast<const char *>(attr->name)) });
                }
                for (xmlNode *ac = child->children; ac; ac = ac->next) {
                    if (ac->type != XML_ELEMENT_NODE || !ac->name) {
                        continue;
                    }
                    if (hasElementChildren(ac)) {
                        action.hasNestedChildren = true;
                        continue;
                    }
                    const QString childName =
                            QString::fromUtf8(reinterpret_cast<const char *>(ac->name));
                    const QString childVal = nodeContent(ac);
                    if (!childName.compare(QStringLiteral("name"), Qt::CaseInsensitive)
                        && action.name.isEmpty()) {
                        action.name = childVal;
                    } else {
                        action.params.append({ childName, childVal });
                    }
                }
                entry.actions.append(action);
            }

            entry.isComplex =
                    (entry.actions.size() != 1) || entry.actions[0].hasNestedChildren;
            cfg.entries.append(entry);
        }
    }

    return cfg;
}

void saveMousebinds(MousebindsConfig &config, QVector<void *> &deletedNodes)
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

    xmlNode *mouseNode = findChildElement(root, "mouse");
    bool needMouse = config.doubleClickDirty || (config.defaultDirty && config.hasDefault);
    if (!needMouse) {
        for (const MousebindEntry &e : config.entries) {
            if (e.isNew) {
                needMouse = true;
                break;
            }
        }
    }
    if (!mouseNode && needMouse) {
        mouseNode = ensureChildElement(root, "mouse");
    }
    if (!mouseNode) {
        config.defaultDirty = false;
        config.doubleClickDirty = false;
        return;
    }

    if (config.defaultDirty) {
        removeChildElementsNamed(mouseNode, "default");
        if (config.hasDefault) {
            xmlNode *defNode = xmlNewNode(nullptr, BAD_CAST "default");
            if (mouseNode->children) {
                xmlAddPrevSibling(mouseNode->children, defNode);
            } else {
                xmlAddChild(mouseNode, defNode);
            }
        }
        config.defaultDirty = false;
    }

    if (config.doubleClickDirty) {
        removeAttrCaseInsensitive(mouseNode, "doubleClickTime");
        setChildElementText(mouseNode, "doubleClickTime", QString::number(config.doubleClickTime));
        config.doubleClickDirty = false;
    }

    for (MousebindEntry &entry : config.entries) {
        if (!entry.dirty && !entry.isNew) {
            continue;
        }

        if (entry.isNew) {
            xmlNode *ctxNode = ensureContextNode(mouseNode, entry.context);
            xmlNode *mb = xmlNewChild(ctxNode, nullptr, BAD_CAST "mousebind", nullptr);
            setAttrInPlace(mb, entry.triggerAttr.toUtf8().constData(),
                           entry.triggerValue.toUtf8().constData());
            setAttrInPlace(mb, "action", entry.actionType.toUtf8().constData());
            populateMousebindActions(mb, entry.actions);
            entry.xmlNodePtr = mb;
            entry.isNew = false;
            entry.dirty = false;
        } else if (entry.dirty && entry.xmlNodePtr) {
            xmlNode *mb = static_cast<xmlNode *>(entry.xmlNodePtr);
            xmlNode *targetCtx = ensureContextNode(mouseNode, entry.context);
            if (mb->parent != targetCtx) {
                xmlUnlinkNode(mb);
                xmlAddChild(targetCtx, mb);
            }
            if (entry.triggerAttr == QStringLiteral("direction")) {
                removeAttrCaseInsensitive(mb, "button");
                setAttrInPlace(mb, "direction", entry.triggerValue.toUtf8().constData());
            } else {
                removeAttrCaseInsensitive(mb, "direction");
                setAttrInPlace(mb, "button", entry.triggerValue.toUtf8().constData());
            }
            setAttrInPlace(mb, "action", entry.actionType.toUtf8().constData());
            if (!entry.isComplex) {
                populateMousebindActions(mb, entry.actions);
            }
            entry.dirty = false;
        }
    }

    for (xmlNode *node = mouseNode->children; node;) {
        xmlNode *next = node->next;
        if (isElementNamed(node, "context")) {
            bool hasChildElement = false;
            for (xmlNode *child = node->children; child; child = child->next) {
                if (child->type == XML_ELEMENT_NODE) {
                    hasChildElement = true;
                    break;
                }
            }
            if (!hasChildElement) {
                xmlUnlinkNode(node);
                xmlFreeNode(node);
            }
        }
        node = next;
    }
}

QString formatMousebindActionName(const MousebindEntry &entry)
{
    KeybindEntry tmp;
    tmp.actions = entry.actions;
    return formatActionName(tmp);
}

QString formatMousebindDetails(const MousebindEntry &entry)
{
    KeybindEntry tmp;
    tmp.actions = entry.actions;
    return formatActionDetails(tmp);
}
