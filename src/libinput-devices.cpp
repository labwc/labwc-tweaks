// SPDX-License-Identifier: GPL-2.0-only
#include "libinput-devices.h"
#include <QDir>
#include <QFile>
#include <QtMath>
#include <algorithm>
#include <libxml/tree.h>
#include "xml-utils.h"
#include "xml.h"
#if defined(Q_OS_FREEBSD)
#include <cstring>
#include <sys/sysctl.h>
#include <sys/types.h>
#include <vector>
#elif defined(Q_OS_NETBSD)
#include <array>
#include <cstring>
#include <fcntl.h>
#include <sys/drvctlio.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>
#endif

using namespace XmlUtils;

bool isTouchpadProfileCategory(const QString &category)
{
    const QString trimmed = category.trimmed();
    return trimmed.isEmpty() || !trimmed.compare(QStringLiteral("default"), Qt::CaseInsensitive)
            || !trimmed.compare(QStringLiteral("touchpad"), Qt::CaseInsensitive);
}

bool isPointerOnlyProfileCategory(const QString &category)
{
    const QString trimmed = category.trimmed();
    return !trimmed.compare(QStringLiteral("non-touch"), Qt::CaseInsensitive)
            || !trimmed.compare(QStringLiteral("touch"), Qt::CaseInsensitive);
}

QString defaultScrollMethodForCategory(const QString &category)
{
    return isPointerOnlyProfileCategory(category) ? QStringLiteral("none")
                                                  : QStringLiteral("twoFinger");
}

bool LibinputDeviceProfile::hasSameValues(const LibinputDeviceProfile &other) const
{
    return naturalScroll == other.naturalScroll && leftHanded == other.leftHanded
            && qFuzzyCompare(pointerSpeed + 10.0f, other.pointerSpeed + 10.0f)
            && !accelProfile.compare(other.accelProfile, Qt::CaseInsensitive) && tap == other.tap
            && tapButtonMap == other.tapButtonMap && tapAndDrag == other.tapAndDrag
            && dragLock == other.dragLock && threeFingerDrag == other.threeFingerDrag
            && middleEmulation == other.middleEmulation
            && disableWhileTyping == other.disableWhileTyping && clickMethod == other.clickMethod
            && scrollMethod == other.scrollMethod && scrollButton == other.scrollButton
            && sendEventsMode == other.sendEventsMode
            && qFuzzyCompare(scrollFactor + 10.0f, other.scrollFactor + 10.0f);
}

static void populateProfileFromNode(xmlNode *node, LibinputDeviceProfile &p)
{
    p.scrollMethod = defaultScrollMethodForCategory(p.category);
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
    const QString scrollBtnStr = getAttrOrChildText(node, "scrollButton");
    if (!scrollBtnStr.isEmpty()) {
        bool ok = false;
        const int btn = scrollBtnStr.toInt(&ok);
        if (ok && btn > 0) {
            p.scrollButton = btn;
        }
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

static void writeProfileFieldsDiff(xmlNode *devNode, const LibinputDeviceProfile &p,
                                   const LibinputDeviceProfile &prev)
{
    auto yesNo = [](bool b) { return b ? QStringLiteral("yes") : QStringLiteral("no"); };
    auto writeField = [&](const char *name, const QString &val) {
        removeAttrCaseInsensitive(devNode, name);
        setChildElementText(devNode, name, val);
    };
    const bool pointerOnly = isPointerOnlyProfileCategory(p.category);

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
    if (p.accelProfile.compare(prev.accelProfile, Qt::CaseInsensitive) != 0) {
        writeField("accelProfile", p.accelProfile);
    }
    if (p.middleEmulation != prev.middleEmulation) {
        writeField("middleEmulation", yesNo(p.middleEmulation));
    }
    if (p.scrollMethod.compare(prev.scrollMethod, Qt::CaseInsensitive) != 0) {
        const bool pointerScroll = !p.scrollMethod.compare(QStringLiteral("onbutton"),
                                                           Qt::CaseInsensitive)
                || !p.scrollMethod.compare(QStringLiteral("none"), Qt::CaseInsensitive);
        if (!pointerOnly || pointerScroll) {
            writeField("scrollMethod", p.scrollMethod);
        }
    }
    const bool useScrollBtn =
            !p.scrollMethod.compare(QStringLiteral("onbutton"), Qt::CaseInsensitive)
            && p.scrollButton > 0;
    const bool hadScrollBtn =
            !prev.scrollMethod.compare(QStringLiteral("onbutton"), Qt::CaseInsensitive)
            && prev.scrollButton > 0;
    if (useScrollBtn) {
        if (!hadScrollBtn || p.scrollButton != prev.scrollButton) {
            writeField("scrollButton", QString::number(p.scrollButton));
        }
    } else if (hadScrollBtn) {
        removeAttrCaseInsensitive(devNode, "scrollButton");
        removeChildElementsNamed(devNode, "scrollButton");
    }
    if (!qFuzzyCompare(p.scrollFactor + 10.0f, prev.scrollFactor + 10.0f)) {
        writeField("scrollFactor", QString::number(static_cast<double>(p.scrollFactor), 'g', 4));
    }

    if (pointerOnly) {
        return;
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
    if (p.disableWhileTyping != prev.disableWhileTyping) {
        writeField("disableWhileTyping", yesNo(p.disableWhileTyping));
    }
    if (p.clickMethod != prev.clickMethod) {
        writeField("clickMethod", p.clickMethod);
    }
    if (p.sendEventsMode != prev.sendEventsMode) {
        writeField("sendEventsMode", p.sendEventsMode);
    }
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
    writeProfileFieldsDiff(dev, p, prev);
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
            LibinputDeviceProfile defaults;
            defaults.category = p.category;
            defaults.scrollMethod = defaultScrollMethodForCategory(p.category);
            writeProfileFieldsDiff(dev, p, defaults);
            p.xmlNodePtr = dev;
            p.isNew = false;
            p.dirty = false;
        } else if (p.dirty && p.xmlNodePtr) {
            xmlNode *dev = static_cast<xmlNode *>(p.xmlNodePtr);
            setAttrInPlace(dev, "category", p.category.toUtf8().constData());
            LibinputDeviceProfile prev;
            prev.category = p.category;
            populateProfileFromNode(dev, prev);
            writeProfileFieldsDiff(dev, p, prev);
            p.dirty = false;
        }
    }
}

static QString readTrimmedFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    return QString::fromUtf8(file.readAll()).trimmed();
}

static bool hasCapabilityBit(const QString &bitmapText, int bit)
{
    if (bitmapText.isEmpty() || bit < 0) {
        return false;
    }
    const QStringList words = bitmapText.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    static constexpr int kBitsPerWord = static_cast<int>(sizeof(unsigned long) * 8);
    const int wordIdxFromRight = bit / kBitsPerWord;
    if (wordIdxFromRight >= words.size()) {
        return false;
    }
    const int bitOffset = bit % kBitsPerWord;
    bool ok = false;
    const qulonglong word = words[words.size() - 1 - wordIdxFromRight].toULongLong(&ok, 16);
    if (!ok) {
        return false;
    }
    return (word & (1ULL << bitOffset)) != 0;
}

static QStringList detectSysfsInputDeviceNames(const QString &sysInputPath)
{
    QStringList names;
    const QDir dir(sysInputPath);
    if (!dir.exists()) {
        return names;
    }

    QStringList events = dir.entryList(QStringList() << QStringLiteral("event*"),
                                       QDir::Dirs | QDir::NoDotAndDotDot);
    std::sort(events.begin(), events.end(), [](const QString &a, const QString &b) {
        bool okA = false;
        bool okB = false;
        const int numA = a.mid(5).toInt(&okA);
        const int numB = b.mid(5).toInt(&okB);
        if (okA && okB && numA != numB) {
            return numA < numB;
        }
        return a < b;
    });

    for (const QString &ev : events) {
        const QString devDir = dir.filePath(ev + QStringLiteral("/device"));
        const QString name = readTrimmedFile(devDir + QStringLiteral("/name"));
        if (name.isEmpty()) {
            continue;
        }
        const QString rel = readTrimmedFile(devDir + QStringLiteral("/capabilities/rel"));
        const QString abs = readTrimmedFile(devDir + QStringLiteral("/capabilities/abs"));
        const QString key = readTrimmedFile(devDir + QStringLiteral("/capabilities/key"));

        // Relative pointer (REL_X=0, REL_Y=1, BTN_LEFT=272) or touchpad (ABS_X=0, ABS_Y=1, BTN_TOOL_FINGER=325)
        const bool isRelPointer =
                hasCapabilityBit(rel, 0) && hasCapabilityBit(rel, 1) && hasCapabilityBit(key, 272);
        const bool isTouchpad =
                hasCapabilityBit(abs, 0) && hasCapabilityBit(abs, 1) && hasCapabilityBit(key, 325);
        if ((isRelPointer || isTouchpad) && !names.contains(name)) {
            names.append(name);
        }
    }
    return names;
}

#if defined(Q_OS_FREEBSD)
static bool hasRawCapabilityBit(const std::vector<unsigned long> &bits, int bit)
{
    if (bit < 0) {
        return false;
    }
    static constexpr int kBitsPerWord = static_cast<int>(sizeof(unsigned long) * 8);
    const std::size_t wordIdx = static_cast<std::size_t>(bit / kBitsPerWord);
    if (wordIdx >= bits.size()) {
        return false;
    }
    return (bits[wordIdx] & (1UL << (bit % kBitsPerWord))) != 0;
}

static bool readSysctlBits(const QByteArray &mib, std::vector<unsigned long> &out)
{
    out.clear();
    std::size_t len = 0;
    if (sysctlbyname(mib.constData(), nullptr, &len, nullptr, 0) < 0 || len == 0) {
        return false;
    }
    out.assign((len + sizeof(unsigned long) - 1) / sizeof(unsigned long), 0UL);
    std::size_t bufLen = out.size() * sizeof(unsigned long);
    if (sysctlbyname(mib.constData(), out.data(), &bufLen, nullptr, 0) < 0) {
        out.clear();
        return false;
    }
    return true;
}

static QStringList detectFreeBsdInputDeviceNames()
{
    QStringList names;
    int parentMib[CTL_MAXNAME];
    std::size_t parentLen = CTL_MAXNAME;
    if (sysctlnametomib("kern.evdev.input", parentMib, &parentLen) < 0) {
        return names;
    }

    int oid[CTL_MAXNAME + 2];
    oid[0] = 0;
    oid[1] = 2; // CTL_SYSCTL_NEXT
    std::memcpy(&oid[2], parentMib, parentLen * sizeof(int));
    std::size_t oidLen = parentLen + 2;

    std::vector<int> units;
    int lastUnitOid = -1;

    for (;;) {
        int next[CTL_MAXNAME];
        std::size_t nextLen = sizeof(next);
        if (sysctl(oid, static_cast<unsigned int>(oidLen), next, &nextLen, nullptr, 0) < 0) {
            break;
        }
        const std::size_t nextCount = nextLen / sizeof(int);
        if (nextCount <= parentLen
            || std::memcmp(next, parentMib, parentLen * sizeof(int)) != 0) {
            break;
        }

        if (nextCount >= parentLen + 2 && next[parentLen] != lastUnitOid) {
            lastUnitOid = next[parentLen];
            int nameOid[CTL_MAXNAME + 2];
            nameOid[0] = 0;
            nameOid[1] = 1; // CTL_SYSCTL_NAME
            std::memcpy(&nameOid[2], next, (parentLen + 1) * sizeof(int));
            char oidName[128];
            std::size_t oidNameLen = sizeof(oidName) - 1;
            if (sysctl(nameOid, static_cast<unsigned int>(parentLen + 3), oidName, &oidNameLen,
                       nullptr, 0)
                == 0) {
                oidName[oidNameLen] = '\0';
                const char *dot = std::strrchr(oidName, '.');
                if (dot) {
                    bool ok = false;
                    const int unit = QString::fromLatin1(dot + 1).toInt(&ok);
                    if (ok && unit >= 0) {
                        units.push_back(unit);
                    }
                }
            }
        }

        std::memcpy(&oid[2], next, nextLen);
        oidLen = nextCount + 2;
    }

    std::sort(units.begin(), units.end());
    units.erase(std::unique(units.begin(), units.end()), units.end());

    for (int unit : units) {
        const QByteArray prefix = QStringLiteral("kern.evdev.input.%1.").arg(unit).toLatin1();

        std::size_t nameLen = 0;
        const QByteArray nameMib = prefix + "name";
        if (sysctlbyname(nameMib.constData(), nullptr, &nameLen, nullptr, 0) < 0 || nameLen == 0) {
            continue;
        }
        QByteArray nameBuf(static_cast<int>(nameLen), '\0');
        if (sysctlbyname(nameMib.constData(), nameBuf.data(), &nameLen, nullptr, 0) < 0) {
            continue;
        }
        const void *nul = std::memchr(nameBuf.constData(), '\0', nameLen);
        const std::size_t strLen =
                nul ? static_cast<std::size_t>(static_cast<const char *>(nul) - nameBuf.constData())
                    : nameLen;
        const QString name =
                QString::fromUtf8(nameBuf.constData(), static_cast<int>(strLen)).trimmed();
        if (name.isEmpty()) {
            continue;
        }

        std::vector<unsigned long> relBits;
        std::vector<unsigned long> absBits;
        std::vector<unsigned long> keyBits;
        readSysctlBits(prefix + "rel_bits", relBits);
        readSysctlBits(prefix + "abs_bits", absBits);
        readSysctlBits(prefix + "key_bits", keyBits);

        const bool isRelPointer = hasRawCapabilityBit(relBits, 0) && hasRawCapabilityBit(relBits, 1)
                && hasRawCapabilityBit(keyBits, 272);
        const bool isTouchpad = hasRawCapabilityBit(absBits, 0) && hasRawCapabilityBit(absBits, 1)
                && hasRawCapabilityBit(keyBits, 325);
        if ((isRelPointer || isTouchpad) && !names.contains(name)) {
            names.append(name);
        }
    }
    return names;
}
#elif defined(Q_OS_NETBSD)
static void collectNetBsdWsmouseDevices(int fd, const char *devName, int depth, QStringList &names)
{
    if (depth > 32) {
        return;
    }
    struct devlistargs laa;
    std::memset(&laa, 0, sizeof(laa));
    if (devName && *devName) {
        std::strncpy(laa.l_devname, devName, sizeof(laa.l_devname) - 1);
    }
    if (ioctl(fd, DRVLISTDEV, &laa) == -1 || laa.l_children == 0) {
        return;
    }

    const std::size_t expected = laa.l_children;
    std::vector<std::array<char, 16>> children(expected);
    static_assert(sizeof(std::array<char, 16>) == sizeof(laa.l_childname[0]),
                  "Unexpected drvctl child name buffer size");
    laa.l_childname = reinterpret_cast<char (*)[16]>(children.data());
    if (ioctl(fd, DRVLISTDEV, &laa) == -1) {
        return;
    }

    const std::size_t count = std::min(expected, laa.l_children);
    for (std::size_t i = 0; i < count; ++i) {
        const void *nul = std::memchr(children[i].data(), '\0', children[i].size());
        const std::size_t len =
                nul ? static_cast<std::size_t>(static_cast<const char *>(nul) - children[i].data())
                    : children[i].size();
        const QString child = QString::fromLatin1(children[i].data(), static_cast<int>(len));
        if (child.startsWith(QStringLiteral("wsmouse"))) {
            bool ok = false;
            child.mid(7).toInt(&ok);
            if (ok && !names.contains(child)) {
                names.append(child);
            }
        }
        char childBuf[16];
        std::memset(childBuf, 0, sizeof(childBuf));
        std::memcpy(childBuf, children[i].data(), std::min(len, sizeof(childBuf) - 1));
        collectNetBsdWsmouseDevices(fd, childBuf, depth + 1, names);
    }
}

static QStringList detectNetBsdInputDeviceNames()
{
    QStringList names;
    const int fd = ::open(DRVCTLDEV, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return names;
    }
    collectNetBsdWsmouseDevices(fd, nullptr, 0, names);
    ::close(fd);

    std::sort(names.begin(), names.end(), [](const QString &a, const QString &b) {
        bool okA = false;
        bool okB = false;
        const int numA = a.mid(7).toInt(&okA);
        const int numB = b.mid(7).toInt(&okB);
        if (okA && okB && numA != numB) {
            return numA < numB;
        }
        return a < b;
    });
    return names;
}
#endif

QStringList detectInputDeviceNames(const QString &sysInputPath)
{
    if (!sysInputPath.isEmpty()) {
        return detectSysfsInputDeviceNames(sysInputPath);
    }
#if defined(Q_OS_LINUX)
    return detectSysfsInputDeviceNames(QStringLiteral("/sys/class/input"));
#elif defined(Q_OS_FREEBSD)
    return detectFreeBsdInputDeviceNames();
#elif defined(Q_OS_NETBSD)
    return detectNetBsdInputDeviceNames();
#else
    return {};
#endif
}
