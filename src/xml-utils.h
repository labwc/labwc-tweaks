/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <libxml/tree.h>

namespace XmlUtils {

bool isElementNamed(xmlNode *node, const char *name);
xmlNode *findChildElement(xmlNode *parent, const char *name);
xmlNode *ensureChildElement(xmlNode *parent, const char *name);
bool hasElementChildren(xmlNode *node);
QString nodeContent(xmlNode *node);
QString getAttrCaseInsensitive(xmlNode *node, const char *attrName);
QString getAttrOrChildText(xmlNode *node, const char *name);
void removeAttrCaseInsensitive(xmlNode *node, const char *attrName);
void setAttrInPlace(xmlNode *node, const char *attrName, const char *value);
void removeChildElementsNamed(xmlNode *parent, const char *name);
void setChildElementText(xmlNode *parent, const char *name, const QString &text,
                         bool removeIfEmpty = false);
bool parseBoolText(const QString &value, bool defaultVal);

} // namespace XmlUtils
