// SPDX-License-Identifier: GPL-2.0-only
#include <assert.h>
#include <ctype.h>
#include <glib.h>
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "macros.h"
#include "nodename.h"
#include "parse-bool.h"
#include "xml.h"
#include "xml-prettify.h"

enum xml_mode {
    XML_MODE_SETTING = 0,
    XML_MODE_GETTING,
};

static struct ctx
{
    char *filename;
    xmlDoc *doc;
    xmlXPathContextPtr xpath_ctx_ptr;
    const char *nodename;
    const char *value;
    xmlNode *node;
    enum xml_mode mode;
} ctx;

static void entry(xmlNode *node, char *nodename, char *content)
{
    if (!nodename)
        return;
    if (!strcasecmp(nodename, ctx.nodename)) {
        if (ctx.mode == XML_MODE_SETTING) {
            xmlNodeSetContent(node, (const xmlChar *)ctx.value);
        } else if (ctx.mode == XML_MODE_GETTING) {
            ctx.value = (char *)content;
            ctx.node = node;
        }
    }
}

/**
 * nodename - return simplistic xpath style nodename
 * For example: <A><B><C></C></B></A> is represented by nodename /a/b/c
 */
static char *nodename_xpath_style(xmlNode *node, char *buf, int len)
{
    if (!node || !node->name) {
        return NULL;
    }

    /* Ignore superflous '/text' in node name */
    if (node->parent && !strcmp((char *)node->name, "text")) {
        node = node->parent;
    }

    buf += len;
    *--buf = 0;
    len--;

    for (;;) {
        const char *name = (char *)node->name;
        int i = strlen(name);
        while (--i >= 0) {
            unsigned char c = name[i];
            *--buf = tolower(c);
            if (!--len)
                return buf;
        }
        node = node->parent;
        if (!node || !node->name) {
            *--buf = '/';
            return buf;
        }
        *--buf = '/';
        if (!--len)
            return buf;
    }
}

/**
 * nodename - give xml node an ascii name
 * @node: xml-node
 * @buf: buffer to receive the name
 * @len: size of buffer
 *
 * For example, the xml structure <a><b><c></c></b></a> would return the
 * name c.b.a
 */
static char *nodename(xmlNode *node, char *buf, int len)
{
    if (!node || !node->name) {
        return NULL;
    }

    /* Ignore superfluous 'text.' in node name */
    if (node->parent && !strcmp((char *)node->name, "text")) {
        node = node->parent;
    }

    char *p = buf;
    p[--len] = 0;
    for (;;) {
        const char *name = (char *)node->name;
        char c;
        while ((c = *name++) != 0) {
            *p++ = tolower(c);
            if (!--len) {
                return buf;
            }
        }
        *p = 0;
        node = node->parent;
        if (!node || !node->name) {
            return buf;
        }
        *p++ = '.';
        if (!--len) {
            return buf;
        }
    }
}

static void process_node(xmlNode *node)
{
    char *content;
    static char buffer[256];
    char *name;

    content = (char *)node->content;
    if (xmlIsBlankNode(node)) {
        return;
    }
    name = nodename(node, buffer, sizeof(buffer));
    entry(node, name, content);
}

static void xml_tree_walk(xmlNode *node);

static void traverse(xmlNode *n)
{
    process_node(n);
    for (xmlAttr *attr = n->properties; attr; attr = attr->next) {
        xml_tree_walk(attr->children);
    }
    xml_tree_walk(n->children);
}

static void xml_tree_walk(xmlNode *node)
{
    for (xmlNode *n = node; n && n->name; n = n->next) {
        if (!strcasecmp((char *)n->name, "comment")) {
            continue;
        }
        traverse(n);
    }
}

static const char rcxml_template[] = "<?xml version=\"1.0\"?>\n"
                                     "<labwc_config>\n"
                                     "  <core>\n"
                                     "  </core>\n"
                                     "</labwc_config>\n";

static void create_basic_rcxml(const char *filename)
{
    FILE *file = fopen(filename, "w");
    if (!file) {
        fprintf(stderr, "warn: cannot create file '%s'\n", filename);
        return;
    }
    if (!fwrite(rcxml_template, sizeof(rcxml_template) - 1, 1, file)) {
        fprintf(stderr, "warn: error writing to %s", filename);
    }
    fclose(file);
}

bool xml_init(const char *filename)
{
    LIBXML_TEST_VERSION

    bool success = true;

    if (access(filename, F_OK)) {
        create_basic_rcxml(filename);
    }

    /* Use XML_PARSE_NOBLANKS for xmlSaveFormatFile() to indent properly */
    ctx.filename = strdup(filename);
    ctx.doc = xmlReadFile(filename, NULL, XML_PARSE_NOBLANKS);
    if (!ctx.doc) {
        fprintf(stderr, "warn: xmlReadFile('%s')\n", filename);
        success = false;
    }
    ctx.xpath_ctx_ptr = xmlXPathNewContext(ctx.doc);
    if (!ctx.xpath_ctx_ptr) {
        fprintf(stderr, "warn: xmlXPathNewContext()\n");
        xmlFreeDoc(ctx.doc);
        success = false;
    }
    return success;
}

static void save(const char *filename)
{
    xmlSaveFormatFile(filename, ctx.doc, 1);
    xml_prettify(filename);
}

void xml_save(void)
{
    save(ctx.filename);
}

void xml_save_as(const char *filename)
{
    save(filename);
}

void xml_finish(void)
{
    xmlXPathFreeContext(ctx.xpath_ctx_ptr);
    xmlFreeDoc(ctx.doc);
    xmlCleanupParser();
    free(ctx.filename);
}

void xml_set(const char *nodename, const char *value)
{
    ctx.nodename = nodename;
    ctx.value = value;
    ctx.mode = XML_MODE_SETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));
}

void xml_set_num(const char *nodename, double value)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", value);
    ctx.nodename = nodename;
    ctx.value = buf;
    ctx.mode = XML_MODE_SETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));
}

const char *xml_get(const char *nodename)
{
    ctx.value = NULL;
    ctx.nodename = nodename;
    ctx.mode = XML_MODE_GETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));
    return ctx.value;
}

int xml_get_int(const char *nodename)
{
    ctx.value = NULL;
    ctx.nodename = nodename;
    ctx.mode = XML_MODE_GETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));
    return ctx.value ? atoi(ctx.value) : LAB_INVALID;
}

float xml_get_float(const char *nodename)
{
    ctx.value = NULL;
    ctx.nodename = nodename;
    ctx.mode = XML_MODE_GETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));

    return ctx.value ? atof(ctx.value) : LAB_INVALID;
}

int xml_get_bool_text(const char *nodename)
{
    const char *value = xml_get(nodename);

    /* handle <foo></foo> and <foo /> where no value has been specified */
    if (!value || !*value) {
        return -1;
    }

    /* Parse consistently with labwc */
    return parseBool(value, -1);
}

/* case-insensitive */
static xmlNode *xml_get_node(const char *xpath)
{
    std::string nodename = nodenameFromXPath(xpath);
    ctx.node = NULL;
    ctx.nodename = nodename.c_str();
    ctx.mode = XML_MODE_GETTING;
    xml_tree_walk(xmlDocGetRootElement(ctx.doc));
    return ctx.node;
}

bool xml_node_exists(const char *xpath)
{
    return xml_get_node(xpath) != NULL;
}

void xml_remove_node(const char *xpath)
{
    while (xmlNode *node = xml_get_node(xpath)) {
        if (node->type == XML_TEXT_NODE || node->type == XML_CDATA_SECTION_NODE) {
            node = node->parent;
        }
        if (node == xmlDocGetRootElement(ctx.doc)) {
            return;
        }
        if (node->type == XML_ATTRIBUTE_NODE) {
            xmlRemoveProp((xmlAttr *)node);
        } else {
            xmlUnlinkNode(node);
            xmlFreeNode(node);
        }
    }
}

char *xpath_get_content(const char *xpath_expr)
{
    xmlChar *ret = NULL;
    xmlXPathObjectPtr object = xmlXPathEvalExpression((xmlChar *)xpath_expr, ctx.xpath_ctx_ptr);
    if (!object) {
        fprintf(stderr, "warn: xmlXPathEvalExpression()\n");
        return NULL;
    }
    if (!object->nodesetval) {
        fprintf(stderr, "warn: no nodesetval\n");
        goto out;
    }
    for (int i = 0; i < object->nodesetval->nodeNr; i++) {
        if (!object->nodesetval->nodeTab[i]) {
            continue;
        }

        /* Just grab the first node and go */
        ret = xmlNodeGetContent(object->nodesetval->nodeTab[i]);
        goto out;

        /*
         * We could process the node here and do things like:
         *   xmlNode *children = object->nodesetval->nodeTab[i]->children;
         *   for (xmlNode *cur = children; cur; cur = cur->next) { }
         */
    }

out:
    xmlXPathFreeObject(object);
    return (char *)ret;
}

/* case-sensitive */
static xmlNode *xpath_get_node(xmlChar *expr)
{
    xmlNode *ret = NULL;
    xmlXPathObjectPtr object = xmlXPathEvalExpression(expr, ctx.xpath_ctx_ptr);
    if (!object) {
        fprintf(stderr, "warn: xmlXPathEvalExpression()\n");
        return NULL;
    }
    if (!object->nodesetval) {
        fprintf(stderr, "warn: no nodesetval\n");
        goto out2;
    }

    for (int i = 0; i < object->nodesetval->nodeNr; i++) {
        if (!object->nodesetval->nodeTab[i]) {
            continue;
        }
        ret = object->nodesetval->nodeTab[i];
        break;
    }
out2:
    xmlXPathFreeObject(object);
    return ret;
}

void xpath_add_node(const char *xpath_expr)
{
    // Do not add another entry if the only difference is capitalisation
    if (xml_get_node(xpath_expr)) {
        return;
    }

    /* find existing parent */
    char *parent_expr = strdup(xpath_expr);
    xmlNode *parent_node = NULL;
    while (parent_expr && *parent_expr) {
        parent_node = xpath_get_node((xmlChar *)parent_expr);
        if (parent_node) {
            break;
        }
        char *p = strrchr(parent_expr, '/');
        if (p && *p) {
            *p = '\0';
        } else {
            break;
        }
    }
    assert(parent_expr);
    if (!*parent_expr) {
        /* the whole xpath expression is new, so add to root */
        parent_node = xmlDocGetRootElement(ctx.doc);
    }

    /* add new nodes */
    gchar **nodes = g_strsplit(xpath_expr + strlen(parent_expr), "/", -1);
    for (gchar **s = nodes; *s; s++) {
        if (*s && **s) {
            parent_node = xmlNewChild(parent_node, NULL, (xmlChar *)*s, NULL);
        }
    }
    g_free(parent_expr);
    g_strfreev(nodes);
}

xmlDoc *xml_get_doc(void)
{
    return ctx.doc;
}
