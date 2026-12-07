// SPDX-License-Identifier: GPL-2.0-only
#include "libinput-devices.h"
#include <QtMath>
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"

using namespace XmlUtils;

bool LibinputDeviceProfile::hasSameValues(const LibinputDeviceProfile &other) const
{
    return naturalScroll == other.naturalScroll && leftHanded == other.leftHanded
            && qFuzzyCompare(pointerSpeed + 10.0f, other.pointerSpeed + 10.0f)
            && !accelProfile.compare(other.accelProfile, Qt::CaseInsensitive) && tap == other.tap
            && tapButtonMap == other.tapButtonMap && tapAndDrag == other.tapAndDrag
            && dragLock == other.dragLock && threeFingerDrag == other.threeFingerDrag
            && middleEmulation == other.middleEmulation
            && disableWhileTyping == other.disableWhileTyping && clickMethod == other.clickMethod
            && scrollMethod == other.scrollMethod && sendEventsMode == other.sendEventsMode
            && qFuzzyCompare(scrollFactor + 10.0f, other.scrollFactor + 10.0f);
}

static void populateProfileFromNode(xmlNode *node, LibinputDeviceProfile &p)
{
    p.naturalScroll = parseBoolText(getAttrOrChildText(node, "naturalScroll"), false);
    p.leftHanded = parseBoolText(getAttrOrChildText(node, "leftHanded"), false);

    const QString speedStr = getAttrOrChildText(node, "pointerSpeed");
    if (!speedStr.isEmpty()) {
        bool ok = false;
        const float v = speedStr.toFloat(&ok);
        if (ok) {
            p.pointerSpeed = v;
        }
    }

    const QString accel = getAttrOrChildText(node, "accelProfile");
    if (!accel.isEmpty()) {
        p.accelProfile = accel;
    }

    p.tap = parseBoolText(getAttrOrChildText(node, "tap"), true);
    const QString tbm = getAttrOrChildText(node, "tapButtonMap");
    if (!tbm.isEmpty()) {
        p.tapButtonMap = tbm;
    }
    p.tapAndDrag = parseBoolText(getAttrOrChildText(node, "tapAndDrag"), true);
    p.dragLock = parseBoolText(getAttrOrChildText(node, "dragLock"), false);
    p.threeFingerDrag = parseBoolText(getAttrOrChildText(node, "threeFingerDrag"), false);
    p.middleEmulation = parseBoolText(getAttrOrChildText(node, "middleEmulation"), false);
    p.disableWhileTyping = parseBoolText(getAttrOrChildText(node, "disableWhileTyping"), true);

    const QString clickM = getAttrOrChildText(node, "clickMethod");
    if (!clickM.isEmpty()) {
        p.clickMethod = clickM;
    }
    const QString scrollM = getAttrOrChildText(node, "scrollMethod");
    if (!scrollM.isEmpty()) {
        p.scrollMethod = scrollM;
    }
    const QString sendM = getAttrOrChildText(node, "sendEventsMode");
    if (!sendM.isEmpty()) {
        p.sendEventsMode = sendM;
    }
    const QString factorStr = getAttrOrChildText(node, "scrollFactor");
    if (!factorStr.isEmpty()) {
        bool ok = false;
        const float f = factorStr.toFloat(&ok);
        if (ok) {
            p.scrollFactor = f;
        }
    }
}

static xmlNode *findDefaultDeviceNode(xmlNode *libinputNode)
{
    if (!libinputNode) {
        return nullptr;
    }
    for (xmlNode *node = libinputNode->children; node; node = node->next) {
        if (!isElementNamed(node, "device")) {
            continue;
        }
        const QString cat = getAttrCaseInsensitive(node, "category").trimmed();
        if (cat.isEmpty() || !cat.compare(QStringLiteral("default"), Qt::CaseInsensitive)) {
            return node;
        }
    }
    return nullptr;
}

bool hasMultipleLibinputDevices()
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return false;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *libinputNode = findChildElement(root, "libinput");
    if (!libinputNode) {
        return false;
    }
    int count = 0;
    for (xmlNode *node = libinputNode->children; node; node = node->next) {
        if (isElementNamed(node, "device")) {
            ++count;
            const QString cat = getAttrCaseInsensitive(node, "category").trimmed();
            if (!cat.isEmpty() && cat.compare(QStringLiteral("default"), Qt::CaseInsensitive)) {
                return true;
            }
        }
    }
    return count > 1;
}

LibinputDeviceProfile loadDefaultLibinputProfile()
{
    LibinputDeviceProfile p;
    p.category = QStringLiteral("default");
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return p;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *libinputNode = findChildElement(root, "libinput");
    if (xmlNode *dev = findDefaultDeviceNode(libinputNode)) {
        p.xmlNodePtr = dev;
        populateProfileFromNode(dev, p);
    }
    return p;
}

void saveDefaultLibinputProfile(const LibinputDeviceProfile &p, const LibinputDeviceProfile &prev)
{
    if (p.hasSameValues(prev)) {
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
    xmlNode *libinputNode = ensureChildElement(root, "libinput");
    xmlNode *dev = findDefaultDeviceNode(libinputNode);
    if (!dev) {
        dev = xmlNewChild(libinputNode, nullptr, BAD_CAST "device", nullptr);
    }
    auto yesNo = [](bool b) { return b ? QStringLiteral("yes") : QStringLiteral("no"); };
    if (p.naturalScroll != prev.naturalScroll) {
        setChildElementText(dev, "naturalScroll", yesNo(p.naturalScroll));
    }
    if (p.leftHanded != prev.leftHanded) {
        setChildElementText(dev, "leftHanded", yesNo(p.leftHanded));
    }
    if (p.accelProfile.compare(QStringLiteral("custom"), Qt::CaseInsensitive)
        && !qFuzzyCompare(p.pointerSpeed + 10.0f, prev.pointerSpeed + 10.0f)) {
        setChildElementText(dev, "pointerSpeed",
                            QString::number(static_cast<double>(p.pointerSpeed), 'g', 4));
    }
    if (p.accelProfile != prev.accelProfile) {
        setChildElementText(dev, "accelProfile", p.accelProfile);
    }
    if (p.tap != prev.tap) {
        setChildElementText(dev, "tap", yesNo(p.tap));
    }
    if (p.tapButtonMap != prev.tapButtonMap) {
        setChildElementText(dev, "tapButtonMap", p.tapButtonMap);
    }
    if (p.tapAndDrag != prev.tapAndDrag) {
        setChildElementText(dev, "tapAndDrag", yesNo(p.tapAndDrag));
    }
    if (p.dragLock != prev.dragLock) {
        setChildElementText(dev, "dragLock", yesNo(p.dragLock));
    }
    if (p.threeFingerDrag != prev.threeFingerDrag) {
        setChildElementText(dev, "threeFingerDrag", yesNo(p.threeFingerDrag));
    }
    if (p.middleEmulation != prev.middleEmulation) {
        setChildElementText(dev, "middleEmulation", yesNo(p.middleEmulation));
    }
    if (p.disableWhileTyping != prev.disableWhileTyping) {
        setChildElementText(dev, "disableWhileTyping", yesNo(p.disableWhileTyping));
    }
    if (p.clickMethod != prev.clickMethod) {
        setChildElementText(dev, "clickMethod", p.clickMethod);
    }
    if (p.scrollMethod != prev.scrollMethod) {
        setChildElementText(dev, "scrollMethod", p.scrollMethod);
    }
    if (p.sendEventsMode != prev.sendEventsMode) {
        setChildElementText(dev, "sendEventsMode", p.sendEventsMode);
    }
    if (!qFuzzyCompare(p.scrollFactor + 10.0f, prev.scrollFactor + 10.0f)) {
        setChildElementText(dev, "scrollFactor",
                            QString::number(static_cast<double>(p.scrollFactor), 'g', 4));
    }
}

QVector<LibinputDeviceProfile> loadExtraLibinputProfiles()
{
    QVector<LibinputDeviceProfile> profiles;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return profiles;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *libinputNode = findChildElement(root, "libinput");
    if (!libinputNode) {
        return profiles;
    }

    for (xmlNode *node = libinputNode->children; node; node = node->next) {
        if (!isElementNamed(node, "device")) {
            continue;
        }
        const QString cat = getAttrCaseInsensitive(node, "category").trimmed();
        if (cat.isEmpty() || !cat.compare(QStringLiteral("default"), Qt::CaseInsensitive)) {
            continue;
        }

        LibinputDeviceProfile p;
        p.category = cat;
        p.xmlNodePtr = node;
        populateProfileFromNode(node, p);
        profiles.append(p);
    }

    return profiles;
}

static void writeProfileFields(xmlNode *devNode, const LibinputDeviceProfile &p)
{
    auto yesNo = [](bool b) { return b ? QStringLiteral("yes") : QStringLiteral("no"); };
    setChildElementText(devNode, "naturalScroll", yesNo(p.naturalScroll));
    setChildElementText(devNode, "leftHanded", yesNo(p.leftHanded));
    if (p.accelProfile.compare(QStringLiteral("custom"), Qt::CaseInsensitive)) {
        setChildElementText(devNode, "pointerSpeed",
                            QString::number(static_cast<double>(p.pointerSpeed), 'g', 4));
    }
    setChildElementText(devNode, "accelProfile", p.accelProfile);
    setChildElementText(devNode, "tap", yesNo(p.tap));
    setChildElementText(devNode, "tapButtonMap", p.tapButtonMap);
    setChildElementText(devNode, "tapAndDrag", yesNo(p.tapAndDrag));
    setChildElementText(devNode, "dragLock", yesNo(p.dragLock));
    setChildElementText(devNode, "threeFingerDrag", yesNo(p.threeFingerDrag));
    setChildElementText(devNode, "middleEmulation", yesNo(p.middleEmulation));
    setChildElementText(devNode, "disableWhileTyping", yesNo(p.disableWhileTyping));
    setChildElementText(devNode, "clickMethod", p.clickMethod);
    setChildElementText(devNode, "scrollMethod", p.scrollMethod);
    setChildElementText(devNode, "sendEventsMode", p.sendEventsMode);
    setChildElementText(devNode, "scrollFactor",
                        QString::number(static_cast<double>(p.scrollFactor), 'g', 4));
}

void saveExtraLibinputProfiles(QVector<LibinputDeviceProfile> &profiles,
                               QVector<void *> &deletedNodes)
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

    xmlNode *libinputNode = findChildElement(root, "libinput");
    if (!libinputNode) {
        for (const LibinputDeviceProfile &p : profiles) {
            if (p.isNew) {
                libinputNode = ensureChildElement(root, "libinput");
                break;
            }
        }
    }
    if (!libinputNode) {
        return;
    }

    for (LibinputDeviceProfile &p : profiles) {
        if (!p.dirty && !p.isNew) {
            continue;
        }
        if (p.isNew) {
            xmlNode *dev = xmlNewChild(libinputNode, nullptr, BAD_CAST "device", nullptr);
            setAttrInPlace(dev, "category", p.category.toUtf8().constData());
            writeProfileFields(dev, p);
            p.xmlNodePtr = dev;
            p.isNew = false;
            p.dirty = false;
        } else if (p.dirty && p.xmlNodePtr) {
            xmlNode *dev = static_cast<xmlNode *>(p.xmlNodePtr);
            setAttrInPlace(dev, "category", p.category.toUtf8().constData());
            writeProfileFields(dev, p);
            p.dirty = false;
        }
    }
}
