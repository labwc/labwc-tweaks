/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QStringList>

struct DesktopsConfig
{
    bool useNames = false;
    QStringList names;
    int number = 1;
    QString prefix = QStringLiteral("Workspace");
    int popupTime = 1000;
    bool dirty = false;
};

DesktopsConfig loadDesktopsConfig();
void saveDesktopsConfig(DesktopsConfig &config);
