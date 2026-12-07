// SPDX-License-Identifier: GPL-2.0-only
#include "windowrule.h"
#include <QStringList>
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

const QStringList &windowRulePropertyNames()
{
    static const QStringList names = {
        QStringLiteral("serverDecoration"),
        QStringLiteral("skipTaskbar"),
        QStringLiteral("skipWindowSwitcher"),
        QStringLiteral("fixedPosition"),
        QStringLiteral("ignoreFocusRequest"),
        QStringLiteral("ignoreConfigureRequest"),
        QStringLiteral("allowTearing"),
    };
    return names;
}

QString WindowRuleEntry::propertyValue(const QString &name) const
{
    for (const auto &prop : properties) {
        if (!prop.first.compare(name, Qt::CaseInsensitive)) {
            return prop.second;
        }
    }
    return QString();
}

void WindowRuleEntry::setProperty(const QString &name, const QString &value)
{
    if (value.isEmpty()) {
        properties.removeIf([&name](const QPair<QString, QString> &p) {
            return !p.first.compare(name, Qt::CaseInsensitive);
        });
        return;
    }
    for (auto &prop : properties) {
        if (!prop.first.compare(name, Qt::CaseInsensitive)) {
            prop.first = name;
            prop.second = value;
            return;
        }
    }
    properties.append({ name, value });
}

QVector<WindowRuleEntry> loadWindowRules()
{
    QVector<WindowRuleEntry> result;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return result;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *rulesNode = findChildElement(root, "windowRules");
    if (!rulesNode) {
        return result;
    }

    for (xmlNode *node = rulesNode->children; node; node = node->next) {
        if (!isElementNamed(node, "windowRule")) {
            continue;
        }

        WindowRuleEntry rule;
        rule.xmlNodePtr = node;
        rule.identifier = getAttrOrChildText(node, "identifier");
        rule.title = getAttrOrChildText(node, "title");
        rule.type = getAttrOrChildText(node, "type");
        rule.sandboxEngine = getAttrOrChildText(node, "sandboxEngine");
        rule.sandboxAppId = getAttrOrChildText(node, "sandboxAppId");
        rule.matchOnce = parseBoolText(getAttrOrChildText(node, "matchOnce"), false);

        for (const QString &propName : windowRulePropertyNames()) {
            const QString val = getAttrOrChildText(node, propName.toUtf8().constData());
            if (!val.isEmpty()) {
                rule.setProperty(propName, val);
            }
        }

        for (xmlNode *child = node->children; child; child = child->next) {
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
                const QString childVal = nodeContent(actionChild);
                if (!childName.compare(QStringLiteral("name"), Qt::CaseInsensitive)
                    && action.name.isEmpty()) {
                    action.name = childVal;
                } else {
                    action.params.append({ childName, childVal });
                }
            }
            if (action.hasNestedChildren) {
                rule.isComplex = true;
            }
            rule.actions.append(action);
        }

        result.append(rule);
    }

    return result;
}

static void writeRulePropertiesAndCriteria(xmlNode *node, const WindowRuleEntry &rule)
{
    static const char *criteriaNames[] = {
        "identifier", "title", "type", "sandboxEngine", "sandboxAppId", "matchOnce",
    };
    for (const char *c : criteriaNames) {
        removeAttrCaseInsensitive(node, c);
        removeChildElementsNamed(node, c);
    }
    for (const QString &propName : windowRulePropertyNames()) {
        const QByteArray utf8 = propName.toUtf8();
        removeAttrCaseInsensitive(node, utf8.constData());
        removeChildElementsNamed(node, utf8.constData());
    }

    if (!rule.identifier.isEmpty()) {
        setAttrInPlace(node, "identifier", rule.identifier.toUtf8().constData());
    }
    if (!rule.title.isEmpty()) {
        setAttrInPlace(node, "title", rule.title.toUtf8().constData());
    }
    if (!rule.type.isEmpty()) {
        setAttrInPlace(node, "type", rule.type.toUtf8().constData());
    }
    if (!rule.sandboxEngine.isEmpty()) {
        setAttrInPlace(node, "sandboxEngine", rule.sandboxEngine.toUtf8().constData());
    }
    if (!rule.sandboxAppId.isEmpty()) {
        setAttrInPlace(node, "sandboxAppId", rule.sandboxAppId.toUtf8().constData());
    }
    if (rule.matchOnce) {
        setAttrInPlace(node, "matchOnce", "true");
    }

    for (const auto &prop : rule.properties) {
        if (!prop.second.isEmpty()) {
            setAttrInPlace(node, prop.first.toUtf8().constData(),
                           prop.second.toUtf8().constData());
        }
    }
}

static void populateRuleActions(xmlNode *ruleNode, const QVector<KeybindAction> &actions)
{
    removeChildElementsNamed(ruleNode, "action");
    for (const KeybindAction &action : actions) {
        if (action.name.isEmpty()) {
            continue;
        }
        xmlNode *actionNode = xmlNewChild(ruleNode, nullptr, BAD_CAST "action", nullptr);
        setAttrInPlace(actionNode, "name", action.name.toUtf8().constData());
        for (const auto &param : action.params) {
            if (!param.first.isEmpty()) {
                setAttrInPlace(actionNode, param.first.toUtf8().constData(),
                               param.second.toUtf8().constData());
            }
        }
    }
}

void saveWindowRules(QVector<WindowRuleEntry> &rules, QVector<void *> &deletedNodes)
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

    xmlNode *rulesNode = findChildElement(root, "windowRules");
    if (!rulesNode) {
        for (const WindowRuleEntry &r : rules) {
            if (r.isNew) {
                rulesNode = ensureChildElement(root, "windowRules");
                break;
            }
        }
    }
    if (!rulesNode) {
        return;
    }

    for (WindowRuleEntry &rule : rules) {
        if (!rule.dirty && !rule.isNew) {
            continue;
        }
        if (rule.isNew) {
            xmlNode *node = xmlNewChild(rulesNode, nullptr, BAD_CAST "windowRule", nullptr);
            writeRulePropertiesAndCriteria(node, rule);
            populateRuleActions(node, rule.actions);
            rule.xmlNodePtr = node;
            rule.isNew = false;
            rule.dirty = false;
        } else if (rule.dirty && rule.xmlNodePtr) {
            xmlNode *node = static_cast<xmlNode *>(rule.xmlNodePtr);
            writeRulePropertiesAndCriteria(node, rule);
            if (!rule.isComplex) {
                populateRuleActions(node, rule.actions);
            }
            rule.dirty = false;
        }
    }
}

QString formatWindowRuleSummary(const WindowRuleEntry &rule)
{
    QStringList parts;
    for (const auto &prop : rule.properties) {
        parts.append(QStringLiteral("%1=%2").arg(prop.first, prop.second));
    }
    for (const KeybindAction &action : rule.actions) {
        QStringList pList;
        for (const auto &p : action.params) {
            pList.append(QStringLiteral("%1=%2").arg(p.first, p.second));
        }
        if (pList.isEmpty()) {
            parts.append(action.name);
        } else {
            parts.append(QStringLiteral("%1(%2)").arg(action.name, pList.join(QStringLiteral(" "))));
        }
    }
    return parts.join(QStringLiteral(", "));
}
