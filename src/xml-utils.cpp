// SPDX-License-Identifier: GPL-2.0-only
#include "xml-utils.h"
#include <cstring>
#include <strings.h>
#include "parse-bool.h"

namespace XmlUtils {

bool isElementNamed(xmlNode *node, const char *name)
{
    return node && node->type == XML_ELEMENT_NODE && node->name
            && !strcasecmp(reinterpret_cast<const char *>(node->name), name);
}

xmlNode *findChildElement(xmlNode *parent, const char *name)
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

xmlNode *ensureChildElement(xmlNode *parent, const char *name)
{
    if (!parent) {
        return nullptr;
    }
    xmlNode *existing = findChildElement(parent, name);
    if (existing) {
        return existing;
    }
    return xmlNewChild(parent, nullptr, BAD_CAST name, nullptr);
}

bool hasElementChildren(xmlNode *node)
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

QString nodeContent(xmlNode *node)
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

QString getAttrCaseInsensitive(xmlNode *node, const char *attrName)
{
    if (!node) {
        return QString();
    }
    for (xmlAttr *attr = node->properties; attr; attr = attr->next) {
        if (attr->name && !strcasecmp(reinterpret_cast<const char *>(attr->name), attrName)) {
            xmlChar *rawVal = xmlGetProp(node, attr->name);
            QString val = rawVal ? QString::fromUtf8(reinterpret_cast<const char *>(rawVal))
                                 : QString();
            if (rawVal) {
                xmlFree(rawVal);
            }
            return val;
        }
    }
    return QString();
}

QString getAttrOrChildText(xmlNode *node, const char *name)
{
    if (!node) {
        return QString();
    }
    const QString attr = getAttrCaseInsensitive(node, name);
    if (!attr.isEmpty()) {
        return attr;
    }
    if (xmlNode *child = findChildElement(node, name)) {
        return nodeContent(child);
    }
    return QString();
}

void removeAttrCaseInsensitive(xmlNode *node, const char *attrName)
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

void setAttrInPlace(xmlNode *node, const char *attrName, const char *value)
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

void removeChildElementsNamed(xmlNode *parent, const char *name)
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

void setChildElementText(xmlNode *parent, const char *name, const QString &text,
                         bool removeIfEmpty)
{
    if (!parent) {
        return;
    }
    if (removeIfEmpty && text.isEmpty()) {
        removeChildElementsNamed(parent, name);
        return;
    }
    xmlNode *child = findChildElement(parent, name);
    if (!child) {
        child = xmlNewChild(parent, nullptr, BAD_CAST name, nullptr);
    }
    xmlNodeSetContent(child, BAD_CAST text.toUtf8().constData());
}

bool parseBoolText(const QString &value, bool defaultVal)
{
    const QString trimmed = value.trimmed();
    if (trimmed.isEmpty()) {
        return defaultVal;
    }
    return parseBool(trimmed.toUtf8().constData(), defaultVal ? 1 : 0) != 0;
}

} // namespace XmlUtils
