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
    auto writeField = [&](const char *name, const QString &val) {
        removeAttrCaseInsensitive(dev, name);
        setChildElementText(dev, name, val);
    };
    if (p.naturalScroll != prev.naturalScroll) {
        writeField("naturalScroll", yesNo(p.naturalScroll));
    }
    if (p.leftHanded != prev.leftHanded) {
        writeField("leftHanded", yesNo(p.leftHanded));
    }
    if (p.accelProfile.compare(QStringLiteral("custom"), Qt::CaseInsensitive)
        && !qFuzzyCompare(p.pointerSpeed + 10.0f, prev.pointerSpeed + 10.0f)) {
        writeField("pointerSpeed", QString::number(static_cast<double>(p.pointerSpeed), 'g', 4));
    }
    if (p.accelProfile != prev.accelProfile) {
        writeField("accelProfile", p.accelProfile);
    }
    if (p.tap != prev.tap) {
        writeField("tap", yesNo(p.tap));
    }
    if (p.tapButtonMap != prev.tapButtonMap) {
        writeField("tapButtonMap", p.tapButtonMap);
    }
    if (p.tapAndDrag != prev.tapAndDrag) {
        writeField("tapAndDrag", yesNo(p.tapAndDrag));
    }
    if (p.dragLock != prev.dragLock) {
        writeField("dragLock", yesNo(p.dragLock));
    }
    if (p.threeFingerDrag != prev.threeFingerDrag) {
        writeField("threeFingerDrag", yesNo(p.threeFingerDrag));
    }
    if (p.middleEmulation != prev.middleEmulation) {
        writeField("middleEmulation", yesNo(p.middleEmulation));
    }
    if (p.disableWhileTyping != prev.disableWhileTyping) {
        writeField("disableWhileTyping", yesNo(p.disableWhileTyping));
    }
    if (p.clickMethod != prev.clickMethod) {
        writeField("clickMethod", p.clickMethod);
    }
    if (p.scrollMethod != prev.scrollMethod) {
        writeField("scrollMethod", p.scrollMethod);
    }
    if (p.sendEventsMode != prev.sendEventsMode) {
        writeField("sendEventsMode", p.sendEventsMode);
    }
    if (!qFuzzyCompare(p.scrollFactor + 10.0f, prev.scrollFactor + 10.0f)) {
        writeField("scrollFactor", QString::number(static_cast<double>(p.scrollFactor), 'g', 4));
    }
}

QString loadDefaultCalibrationMatrix()
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return QString();
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *libinputNode = findChildElement(root, "libinput");
    if (xmlNode *dev = findDefaultDeviceNode(libinputNode)) {
        return getAttrOrChildText(dev, "calibrationMatrix");
    }
    return QString();
}

AccelCurveData loadDefaultAccelCurve(const QString &curveName)
{
    AccelCurveData data;
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return data;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    xmlNode *libinputNode = findChildElement(root, "libinput");
    xmlNode *dev = findDefaultDeviceNode(libinputNode);
    if (!dev) {
        return data;
    }
    if (xmlNode *curveNode = findChildElement(dev, curveName.toUtf8().constData())) {
        data.defined = true;
        data.step = getAttrOrChildText(curveNode, "step");
        data.points = getAttrOrChildText(curveNode, "points");
    }
    return data;
}

void saveDefaultAccelCurve(const QString &curveName, bool defined, const QString &step,
                           const QString &points)
{
    xmlDoc *doc = xml_get_doc();
    if (!doc) {
        return;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if (!root) {
        return;
    }
    xmlNode *libinputNode = findChildElement(root, "libinput");
    xmlNode *dev = findDefaultDeviceNode(libinputNode);
    if (!defined) {
        if (dev) {
            removeChildElementsNamed(dev, curveName.toUtf8().constData());
        }
        return;
    }

    if (!libinputNode) {
        libinputNode = ensureChildElement(root, "libinput");
    }
    if (!dev) {
        dev = xmlNewChild(libinputNode, nullptr, BAD_CAST "device", nullptr);
    }
    const QByteArray curveUtf8 = curveName.toUtf8();
    removeChildElementsNamed(dev, curveUtf8.constData());
    xmlNode *curveNode = xmlNewChild(dev, nullptr, BAD_CAST curveUtf8.constData(), nullptr);
    setChildElementText(curveNode, "step", step);
    setChildElementText(curveNode, "points", points);
}

void saveDefaultCalibrationMatrix(const QString &matrix)
{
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
    removeAttrCaseInsensitive(dev, "calibrationMatrix");
    setChildElementText(dev, "calibrationMatrix", matrix.trimmed(), true);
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
    auto writeField = [&](const char *name, const QString &val) {
        removeAttrCaseInsensitive(devNode, name);
        setChildElementText(devNode, name, val);
    };
    writeField("naturalScroll", yesNo(p.naturalScroll));
    writeField("leftHanded", yesNo(p.leftHanded));
    if (p.accelProfile.compare(QStringLiteral("custom"), Qt::CaseInsensitive)) {
        writeField("pointerSpeed", QString::number(static_cast<double>(p.pointerSpeed), 'g', 4));
    }
    writeField("accelProfile", p.accelProfile);
    writeField("tap", yesNo(p.tap));
    writeField("tapButtonMap", p.tapButtonMap);
    writeField("tapAndDrag", yesNo(p.tapAndDrag));
    writeField("dragLock", yesNo(p.dragLock));
    writeField("threeFingerDrag", yesNo(p.threeFingerDrag));
    writeField("middleEmulation", yesNo(p.middleEmulation));
    writeField("disableWhileTyping", yesNo(p.disableWhileTyping));
    writeField("clickMethod", p.clickMethod);
    writeField("scrollMethod", p.scrollMethod);
    writeField("sendEventsMode", p.sendEventsMode);
    writeField("scrollFactor", QString::number(static_cast<double>(p.scrollFactor), 'g', 4));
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
