/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QString>
#include <QStringList>
#include <QVector>
#include "keybind.h"

struct MousebindEntry
{
    QString context;
    QString triggerAttr = QStringLiteral("button");
    QString triggerValue;
    QString actionType = QStringLiteral("Press");
    QVector<KeybindAction> actions;
    bool isComplex = false;
    bool dirty = false;
    bool isNew = false;
    void *xmlNodePtr = nullptr;
};

struct MousebindsConfig
{
    int doubleClickTime = 500;
    bool doubleClickDirty = false;
    bool hasDefault = false;
    bool defaultDirty = false;
    QVector<MousebindEntry> entries;
};

const QStringList &mousebindContexts();
MousebindsConfig loadMousebinds();
void saveMousebinds(MousebindsConfig &config, QVector<void *> &deletedNodes);
QString formatMousebindActionName(const MousebindEntry &entry);
QString formatMousebindDetails(const MousebindEntry &entry);
