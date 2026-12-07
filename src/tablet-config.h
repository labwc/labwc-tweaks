/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QVector>

struct TabletButtonMap
{
    QString button;
    QString to;
};

struct TabletConfig
{
    int rotate = 0;
    bool mouseEmulation = false;
    QString mapToOutput;
    double areaTop = 0.0;
    double areaLeft = 0.0;
    double areaWidth = 0.0;
    double areaHeight = 0.0;
    QVector<TabletButtonMap> maps;

    QString toolMotion = QStringLiteral("absolute");
    double relativeMotionSensitivity = 1.0;

    bool tabletDirty = false;
    bool toolDirty = false;
};

TabletConfig loadTabletConfig();
void saveTabletConfig(TabletConfig &config);
