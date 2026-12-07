// SPDX-License-Identifier: GPL-2.0-only
#include "desktops-config.h"
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

DesktopsConfig loadDesktopsConfig()
{
    DesktopsConfig cfg;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return cfg;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *desktopsNode = findChildElement(root, "desktops");
    if (!desktopsNode) {
        return cfg;
    }

    const QString popupStr = getAttrOrChildText(desktopsNode, "popupTime");
    if (!popupStr.isEmpty()) {
        bool ok = false;
        const int parsed = popupStr.toInt(&ok);
        if (ok && parsed >= 0) {
            cfg.popupTime = parsed;
        }
    }

    const QString prefixStr = getAttrOrChildText(desktopsNode, "prefix");
    if (!prefixStr.isEmpty()) {
        cfg.prefix = prefixStr;
    }

    const QString numberStr = getAttrOrChildText(desktopsNode, "number");
    if (!numberStr.isEmpty()) {
        bool ok = false;
        const int parsed = numberStr.toInt(&ok);
        if (ok && parsed >= 1) {
            cfg.number = parsed;
        }
    }

    if (xmlNode *namesNode = findChildElement(desktopsNode, "names")) {
        for (xmlNode *child = namesNode->children; child; child = child->next) {
            if (isElementNamed(child, "name")) {
                const QString name = nodeContent(child);
                if (!name.isEmpty()) {
                    cfg.names.append(name);
                }
            }
        }
        if (!cfg.names.isEmpty()) {
            cfg.useNames = true;
        }
    }

    return cfg;
}

void saveDesktopsConfig(DesktopsConfig &config)
{
    if (!config.dirty) {
        return;
    }

    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }

    xmlNode *desktopsNode = ensureChildElement(root, "desktops");
    removeAttrCaseInsensitive(desktopsNode, "number");
    removeAttrCaseInsensitive(desktopsNode, "popupTime");
    removeAttrCaseInsensitive(desktopsNode, "prefix");
    removeChildElementsNamed(desktopsNode, "number");
    removeChildElementsNamed(desktopsNode, "popupTime");
    removeChildElementsNamed(desktopsNode, "prefix");
    removeChildElementsNamed(desktopsNode, "names");

    setChildElementText(desktopsNode, "popupTime", QString::number(config.popupTime));

    if (config.useNames && !config.names.isEmpty()) {
        xmlNode *namesNode = xmlNewChild(desktopsNode, nullptr, BAD_CAST "names", nullptr);
        for (const QString &name : config.names) {
            if (!name.trimmed().isEmpty()) {
                xmlNewChild(namesNode, nullptr, BAD_CAST "name",
                            BAD_CAST name.trimmed().toUtf8().constData());
            }
        }
    } else {
        setChildElementText(desktopsNode, "number", QString::number(qMax(1, config.number)));
        if (!config.prefix.trimmed().isEmpty()) {
            setChildElementText(desktopsNode, "prefix", config.prefix.trimmed());
        }
    }

    config.dirty = false;
}
