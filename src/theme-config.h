/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

struct ThemeFontConfig
{
    QString place;
    QString name = QStringLiteral("sans");
    int size = 10;
    QString slant = QStringLiteral("normal");
    QString weight = QStringLiteral("normal");
    bool defined = false;
    bool dirty = false;
    void *xmlNodePtr = nullptr;
};

const QStringList &themeFontPlaces();
QVector<ThemeFontConfig> loadThemeFonts();
void saveThemeFonts(QVector<ThemeFontConfig> &fonts);
