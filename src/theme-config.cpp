// SPDX-License-Identifier: GPL-2.0-only
#include "theme-config.h"
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

const QStringList &themeFontPlaces()
{
    static const QStringList places = {
        QStringLiteral("ActiveWindow"),
        QStringLiteral("InActiveWindow"),
        QStringLiteral("MenuHeader"),
        QStringLiteral("MenuItem"),
        QStringLiteral("OnScreenDisplay"),
    };
    return places;
}

QVector<ThemeFontConfig> loadThemeFonts()
{
    QVector<ThemeFontConfig> result;
    for (const QString &place : themeFontPlaces()) {
        ThemeFontConfig cfg;
        cfg.place = place;
        result.append(cfg);
    }

    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return result;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *themeNode = findChildElement(root, "theme");
    if (!themeNode) {
        return result;
    }

    for (xmlNode *node = themeNode->children; node; node = node->next) {
        if (!isElementNamed(node, "font")) {
            continue;
        }
        const QString place = getAttrCaseInsensitive(node, "place");
        if (place.isEmpty()) {
            continue;
        }

        for (ThemeFontConfig &cfg : result) {
            if (!cfg.place.compare(place, Qt::CaseInsensitive)) {
                cfg.defined = true;
                cfg.xmlNodePtr = node;
                const QString name = getAttrOrChildText(node, "name");
                if (!name.isEmpty()) {
                    cfg.name = name;
                }
                const QString sizeStr = getAttrOrChildText(node, "size");
                bool ok = false;
                const int parsedSize = sizeStr.toInt(&ok);
                if (ok && parsedSize > 0) {
                    cfg.size = parsedSize;
                }
                const QString slant = getAttrOrChildText(node, "slant");
                if (!slant.isEmpty()) {
                    cfg.slant = slant;
                }
                const QString weight = getAttrOrChildText(node, "weight");
                if (!weight.isEmpty()) {
                    cfg.weight = weight;
                }
                break;
            }
        }
    }

    return result;
}

void saveThemeFonts(QVector<ThemeFontConfig> &fonts)
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }

    xmlNode *themeNode = findChildElement(root, "theme");
    for (const ThemeFontConfig &cfg : fonts) {
        if (cfg.dirty && cfg.defined && !themeNode) {
            themeNode = ensureChildElement(root, "theme");
            break;
        }
    }

    for (ThemeFontConfig &cfg : fonts) {
        if (!cfg.dirty) {
            continue;
        }

        if (!cfg.defined) {
            if (cfg.xmlNodePtr) {
                xmlNode *node = static_cast<xmlNode *>(cfg.xmlNodePtr);
                xmlUnlinkNode(node);
                xmlFreeNode(node);
                cfg.xmlNodePtr = nullptr;
            }
            cfg.dirty = false;
            continue;
        }

        xmlNode *node = static_cast<xmlNode *>(cfg.xmlNodePtr);
        if (!node && themeNode) {
            node = xmlNewChild(themeNode, nullptr, BAD_CAST "font", nullptr);
            setAttrInPlace(node, "place", cfg.place.toUtf8().constData());
            cfg.xmlNodePtr = node;
        }
        if (node) {
            removeAttrCaseInsensitive(node, "name");
            removeAttrCaseInsensitive(node, "size");
            removeAttrCaseInsensitive(node, "slant");
            removeAttrCaseInsensitive(node, "weight");
            setChildElementText(node, "name", cfg.name);
            setChildElementText(node, "size", QString::number(cfg.size));
            setChildElementText(node, "slant", cfg.slant);
            setChildElementText(node, "weight", cfg.weight);
        }
        cfg.dirty = false;
    }
}
