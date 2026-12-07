/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QVector>

struct SwitcherField
{
    QString content;
    QString width;
    QString format;
};

struct WindowSwitcherConfig
{
    bool preview = true;
    bool outlines = true;
    bool allWorkspaces = false;
    bool unshade = true;
    bool osdShow = true;
    QString osdStyle = QStringLiteral("classic");
    QString osdOutput = QStringLiteral("all");
    QString thumbnailLabelFormat = QStringLiteral("%T");
    QVector<SwitcherField> fields;
    bool dirty = false;
};

WindowSwitcherConfig loadWindowSwitcherConfig();
void saveWindowSwitcherConfig(WindowSwitcherConfig &config);
