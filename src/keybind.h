/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QPair>
#include <QString>
#include <QVector>
#include <Qt>

struct KeybindAction
{
    QString name;
    QVector<QPair<QString, QString>> params;
    bool hasNestedChildren = false;

    QString paramValue(const QString &key) const;
    void setParam(const QString &key, const QString &value);
};

struct KeybindEntry
{
    QString key;
    QVector<KeybindAction> actions;
    QVector<QPair<QString, QString>> extraAttrs;
    bool isComplex = false;
    bool dirty = false;
    bool isNew = false;
    void *xmlNodePtr = nullptr;

    QString extraAttrValue(const QString &name) const;
    void setExtraAttr(const QString &name, const QString &value);
    void removeExtraAttr(const QString &name);
};

struct KeybindConfig
{
    QVector<KeybindEntry> entries;
    bool hasDefault = false;
    bool defaultDirty = false;
};

KeybindConfig loadKeybinds();
void saveKeybinds(KeybindConfig &config, QVector<void *> &deletedNodes);

QString formatActionName(const KeybindEntry &entry);
QString formatActionDetails(const KeybindEntry &entry);

QString qtKeyToLabwcKey(Qt::KeyboardModifiers mods, int qtKey, quint32 nativeVirtualKey = 0);
bool isValidLabwcKey(const QString &key);
