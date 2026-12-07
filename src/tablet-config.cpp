// SPDX-License-Identifier: GPL-2.0-only
#include "tablet-config.h"
#include <QtGlobal>
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

TabletConfig loadTabletConfig()
{
    TabletConfig cfg;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return cfg;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return cfg;
    }

    if (xmlNode *tabletNode = findChildElement(root, "tablet")) {
        bool ok = false;
        const int rot = getAttrOrChildText(tabletNode, "rotate").toInt(&ok);
        if (ok) {
            cfg.rotate = rot;
        }
        cfg.mouseEmulation =
                parseBoolText(getAttrOrChildText(tabletNode, "mouseEmulation"), false);
        cfg.mapToOutput = getAttrOrChildText(tabletNode, "mapToOutput");

        if (xmlNode *areaNode = findChildElement(tabletNode, "area")) {
            cfg.areaTop = getAttrOrChildText(areaNode, "top").toDouble();
            cfg.areaLeft = getAttrOrChildText(areaNode, "left").toDouble();
            cfg.areaWidth = getAttrOrChildText(areaNode, "width").toDouble();
            cfg.areaHeight = getAttrOrChildText(areaNode, "height").toDouble();
        }

        for (xmlNode *child = tabletNode->children; child; child = child->next) {
            if (!isElementNamed(child, "map")) {
                continue;
            }
            const QString btn = getAttrOrChildText(child, "button");
            const QString to = getAttrOrChildText(child, "to");
            if (!btn.isEmpty() && !to.isEmpty()) {
                cfg.maps.append({ btn, to });
            }
        }
    }

    if (xmlNode *toolNode = findChildElement(root, "tabletTool")) {
        const QString motion = getAttrOrChildText(toolNode, "motion");
        if (!motion.isEmpty()) {
            cfg.toolMotion = motion;
        }
        bool ok = false;
        const double sens =
                getAttrOrChildText(toolNode, "relativeMotionSensitivity").toDouble(&ok);
        if (ok && sens > 0.0) {
            cfg.relativeMotionSensitivity = sens;
        }
    }

    return cfg;
}

void saveTabletConfig(TabletConfig &config)
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }

    if (config.tabletDirty) {
        xmlNode *tabletNode = ensureChildElement(root, "tablet");
        removeChildElementsNamed(tabletNode, "rotate");
        removeChildElementsNamed(tabletNode, "mouseEmulation");
        setAttrInPlace(tabletNode, "rotate", QString::number(config.rotate).toUtf8().constData());
        setAttrInPlace(tabletNode, "mouseEmulation", config.mouseEmulation ? "yes" : "no");

        removeAttrCaseInsensitive(tabletNode, "mapToOutput");
        setChildElementText(tabletNode, "mapToOutput", config.mapToOutput.trimmed(), true);

        if (qFuzzyIsNull(config.areaTop) && qFuzzyIsNull(config.areaLeft)
            && qFuzzyIsNull(config.areaWidth) && qFuzzyIsNull(config.areaHeight)) {
            removeChildElementsNamed(tabletNode, "area");
        } else {
            xmlNode *areaNode = ensureChildElement(tabletNode, "area");
            setAttrInPlace(areaNode, "top",
                           QString::number(config.areaTop, 'g', 6).toUtf8().constData());
            setAttrInPlace(areaNode, "left",
                           QString::number(config.areaLeft, 'g', 6).toUtf8().constData());
            setAttrInPlace(areaNode, "width",
                           QString::number(config.areaWidth, 'g', 6).toUtf8().constData());
            setAttrInPlace(areaNode, "height",
                           QString::number(config.areaHeight, 'g', 6).toUtf8().constData());
        }

        removeChildElementsNamed(tabletNode, "map");
        for (const TabletButtonMap &m : config.maps) {
            if (m.button.trimmed().isEmpty() || m.to.trimmed().isEmpty()) {
                continue;
            }
            xmlNode *mapNode = xmlNewChild(tabletNode, nullptr, BAD_CAST "map", nullptr);
            setAttrInPlace(mapNode, "button", m.button.trimmed().toUtf8().constData());
            setAttrInPlace(mapNode, "to", m.to.trimmed().toUtf8().constData());
        }
        config.tabletDirty = false;
    }

    if (config.toolDirty) {
        xmlNode *toolNode = ensureChildElement(root, "tabletTool");
        removeChildElementsNamed(toolNode, "motion");
        removeChildElementsNamed(toolNode, "relativeMotionSensitivity");
        setAttrInPlace(toolNode, "motion", config.toolMotion.toUtf8().constData());
        setAttrInPlace(toolNode, "relativeMotionSensitivity",
                       QString::number(config.relativeMotionSensitivity, 'g', 6)
                               .toUtf8()
                               .constData());
        config.toolDirty = false;
    }
}
