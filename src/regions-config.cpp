// SPDX-License-Identifier: GPL-2.0-only
#include "regions-config.h"
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

QVector<SnapRegion> defaultSnapRegions()
{
    return {
        { QStringLiteral("top-left"), QStringLiteral("0%"), QStringLiteral("0%"),
          QStringLiteral("50%"), QStringLiteral("50%") },
        { QStringLiteral("top"), QStringLiteral("0%"), QStringLiteral("0%"),
          QStringLiteral("100%"), QStringLiteral("50%") },
        { QStringLiteral("top-right"), QStringLiteral("50%"), QStringLiteral("0%"),
          QStringLiteral("50%"), QStringLiteral("50%") },
        { QStringLiteral("left"), QStringLiteral("0%"), QStringLiteral("0%"),
          QStringLiteral("50%"), QStringLiteral("100%") },
        { QStringLiteral("center"), QStringLiteral("10%"), QStringLiteral("10%"),
          QStringLiteral("80%"), QStringLiteral("80%") },
        { QStringLiteral("right"), QStringLiteral("50%"), QStringLiteral("0%"),
          QStringLiteral("50%"), QStringLiteral("100%") },
        { QStringLiteral("bottom-left"), QStringLiteral("0%"), QStringLiteral("50%"),
          QStringLiteral("50%"), QStringLiteral("50%") },
        { QStringLiteral("bottom"), QStringLiteral("0%"), QStringLiteral("50%"),
          QStringLiteral("100%"), QStringLiteral("50%") },
        { QStringLiteral("bottom-right"), QStringLiteral("50%"), QStringLiteral("50%"),
          QStringLiteral("50%"), QStringLiteral("50%") },
    };
}

RegionsMarginsConfig loadRegionsMarginsConfig()
{
    RegionsMarginsConfig cfg;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return cfg;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return cfg;
    }

    if (xmlNode *regionsNode = findChildElement(root, "regions")) {
        for (xmlNode *child = regionsNode->children; child; child = child->next) {
            if (!isElementNamed(child, "region")) {
                continue;
            }
            SnapRegion r;
            r.name = getAttrOrChildText(child, "name");
            r.x = getAttrOrChildText(child, "x");
            r.y = getAttrOrChildText(child, "y");
            r.width = getAttrOrChildText(child, "width");
            r.height = getAttrOrChildText(child, "height");
            if (!r.name.isEmpty()) {
                cfg.regions.append(r);
            }
        }
    }

    for (xmlNode *child = root->children; child; child = child->next) {
        if (!isElementNamed(child, "margin")) {
            continue;
        }
        ScreenMargin m;
        m.top = getAttrOrChildText(child, "top").toInt();
        m.bottom = getAttrOrChildText(child, "bottom").toInt();
        m.left = getAttrOrChildText(child, "left").toInt();
        m.right = getAttrOrChildText(child, "right").toInt();
        m.output = getAttrOrChildText(child, "output");
        cfg.margins.append(m);
    }

    return cfg;
}

void saveRegionsMarginsConfig(RegionsMarginsConfig &config)
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }

    if (config.regionsDirty) {
        removeChildElementsNamed(root, "regions");
        if (!config.regions.isEmpty()) {
            xmlNode *regionsNode = xmlNewChild(root, nullptr, BAD_CAST "regions", nullptr);
            for (const SnapRegion &r : config.regions) {
                xmlNode *node = xmlNewChild(regionsNode, nullptr, BAD_CAST "region", nullptr);
                setAttrInPlace(node, "name", r.name.toUtf8().constData());
                setAttrInPlace(node, "x", r.x.toUtf8().constData());
                setAttrInPlace(node, "y", r.y.toUtf8().constData());
                setAttrInPlace(node, "width", r.width.toUtf8().constData());
                setAttrInPlace(node, "height", r.height.toUtf8().constData());
            }
        }
        config.regionsDirty = false;
    }

    if (config.marginsDirty) {
        removeChildElementsNamed(root, "margin");
        for (const ScreenMargin &m : config.margins) {
            xmlNode *node = xmlNewChild(root, nullptr, BAD_CAST "margin", nullptr);
            setAttrInPlace(node, "top", QString::number(m.top).toUtf8().constData());
            setAttrInPlace(node, "bottom", QString::number(m.bottom).toUtf8().constData());
            setAttrInPlace(node, "left", QString::number(m.left).toUtf8().constData());
            setAttrInPlace(node, "right", QString::number(m.right).toUtf8().constData());
            if (!m.output.trimmed().isEmpty()) {
                setAttrInPlace(node, "output", m.output.trimmed().toUtf8().constData());
            }
        }
        config.marginsDirty = false;
    }
}
