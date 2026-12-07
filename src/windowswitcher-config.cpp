// SPDX-License-Identifier: GPL-2.0-only
#include "windowswitcher-config.h"
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

static const char *boolToYesNo(bool v)
{
    return v ? "yes" : "no";
}

WindowSwitcherConfig loadWindowSwitcherConfig()
{
    WindowSwitcherConfig cfg;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return cfg;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *wsNode = findChildElement(root, "windowSwitcher");
    if (!wsNode) {
        return cfg;
    }

    cfg.preview = parseBoolText(getAttrOrChildText(wsNode, "preview"), true);
    cfg.outlines = parseBoolText(getAttrOrChildText(wsNode, "outlines"), true);
    cfg.allWorkspaces = parseBoolText(getAttrOrChildText(wsNode, "allWorkspaces"), false);
    cfg.unshade = parseBoolText(getAttrOrChildText(wsNode, "unshade"), true);

    if (xmlNode *osdNode = findChildElement(wsNode, "osd")) {
        cfg.osdShow = parseBoolText(getAttrOrChildText(osdNode, "show"), true);
        const QString style = getAttrOrChildText(osdNode, "style");
        if (!style.isEmpty()) {
            cfg.osdStyle = style;
        }
        const QString output = getAttrOrChildText(osdNode, "output");
        if (!output.isEmpty()) {
            cfg.osdOutput = output;
        }
        const QString labelFmt = getAttrOrChildText(osdNode, "thumbnailLabelFormat");
        if (!labelFmt.isEmpty()) {
            cfg.thumbnailLabelFormat = labelFmt;
        }
    }

    if (xmlNode *fieldsNode = findChildElement(wsNode, "fields")) {
        for (xmlNode *child = fieldsNode->children; child; child = child->next) {
            if (!isElementNamed(child, "field")) {
                continue;
            }
            SwitcherField f;
            f.content = getAttrOrChildText(child, "content");
            f.width = getAttrOrChildText(child, "width");
            f.format = getAttrOrChildText(child, "format");
            if (!f.content.isEmpty()) {
                cfg.fields.append(f);
            }
        }
    }

    return cfg;
}

void saveWindowSwitcherConfig(WindowSwitcherConfig &config)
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

    xmlNode *wsNode = ensureChildElement(root, "windowSwitcher");
    removeChildElementsNamed(wsNode, "preview");
    removeChildElementsNamed(wsNode, "outlines");
    removeChildElementsNamed(wsNode, "allWorkspaces");
    removeChildElementsNamed(wsNode, "unshade");

    setAttrInPlace(wsNode, "preview", boolToYesNo(config.preview));
    setAttrInPlace(wsNode, "outlines", boolToYesNo(config.outlines));
    setAttrInPlace(wsNode, "allWorkspaces", boolToYesNo(config.allWorkspaces));
    setAttrInPlace(wsNode, "unshade", boolToYesNo(config.unshade));

    xmlNode *osdNode = ensureChildElement(wsNode, "osd");
    removeChildElementsNamed(osdNode, "show");
    removeChildElementsNamed(osdNode, "style");
    removeChildElementsNamed(osdNode, "output");
    removeChildElementsNamed(osdNode, "thumbnailLabelFormat");

    setAttrInPlace(osdNode, "show", boolToYesNo(config.osdShow));
    setAttrInPlace(osdNode, "style", config.osdStyle.toUtf8().constData());
    setAttrInPlace(osdNode, "output", config.osdOutput.toUtf8().constData());
    if (!config.thumbnailLabelFormat.trimmed().isEmpty()) {
        setAttrInPlace(osdNode, "thumbnailLabelFormat",
                       config.thumbnailLabelFormat.trimmed().toUtf8().constData());
    } else {
        removeAttrCaseInsensitive(osdNode, "thumbnailLabelFormat");
    }

    removeChildElementsNamed(wsNode, "fields");
    if (!config.fields.isEmpty()) {
        xmlNode *fieldsNode = xmlNewChild(wsNode, nullptr, BAD_CAST "fields", nullptr);
        for (const SwitcherField &f : config.fields) {
            xmlNode *fieldNode = xmlNewChild(fieldsNode, nullptr, BAD_CAST "field", nullptr);
            setAttrInPlace(fieldNode, "content", f.content.toUtf8().constData());
            if (!f.format.trimmed().isEmpty()) {
                setAttrInPlace(fieldNode, "format", f.format.trimmed().toUtf8().constData());
            }
            if (!f.width.trimmed().isEmpty()) {
                setAttrInPlace(fieldNode, "width", f.width.trimmed().toUtf8().constData());
            }
        }
    }

    config.dirty = false;
}
