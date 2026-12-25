/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct LibinputDeviceProfile
{
    QString category = QStringLiteral("default");
    bool naturalScroll = false;
    bool leftHanded = false;
    float pointerSpeed = 0.0f;
    QString accelProfile = QStringLiteral("adaptive");
    bool tap = true;
    QString tapButtonMap = QStringLiteral("lrm");
    bool tapAndDrag = true;
    bool dragLock = false;
    bool threeFingerDrag = false;
    bool middleEmulation = false;
    bool disableWhileTyping = true;
    QString clickMethod = QStringLiteral("none");
    QString scrollMethod = QStringLiteral("twoFinger");
    int scrollButton = 0;
    QString sendEventsMode = QStringLiteral("yes");
    float scrollFactor = 1.0f;

    bool dirty = false;
    bool isNew = false;
    void *xmlNodePtr = nullptr;

    bool hasSameValues(const LibinputDeviceProfile &other) const;
};

bool isTouchpadProfileCategory(const QString &category);
bool isPointerOnlyProfileCategory(const QString &category);
QString defaultScrollMethodForCategory(const QString &category);

struct AccelCurveData
{
    bool defined = false;
    QString step;
    QString points;
};

bool hasMultipleLibinputDevices();
LibinputDeviceProfile loadDefaultLibinputProfile();
void saveDefaultLibinputProfile(const LibinputDeviceProfile &profile,
                                const LibinputDeviceProfile &previous);
AccelCurveData loadDefaultAccelCurve(const QString &curveName);
void saveDefaultAccelCurve(const QString &curveName, bool defined, const QString &step,
                           const QString &points);
QString loadDefaultCalibrationMatrix();
void saveDefaultCalibrationMatrix(const QString &matrix);
QVector<LibinputDeviceProfile> loadExtraLibinputProfiles();
void saveExtraLibinputProfiles(QVector<LibinputDeviceProfile> &profiles,
                               QVector<void *> &deletedNodes);
QStringList detectInputDeviceNames(const QString &sysInputPath = QString());
