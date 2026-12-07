/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QVector>

struct SnapRegion
{
    QString name;
    QString x;
    QString y;
    QString width;
    QString height;
};

struct ScreenMargin
{
    int top = 0;
    int bottom = 0;
    int left = 0;
    int right = 0;
    QString output;
};

struct RegionsMarginsConfig
{
    QVector<SnapRegion> regions;
    QVector<ScreenMargin> margins;
    bool regionsDirty = false;
    bool marginsDirty = false;
};

QVector<SnapRegion> defaultSnapRegions();
RegionsMarginsConfig loadRegionsMarginsConfig();
void saveRegionsMarginsConfig(RegionsMarginsConfig &config);
