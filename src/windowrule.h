/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QPair>
#include <QString>
#include <QStringList>
#include <QVector>
#include "keybind.h"

struct WindowRuleEntry
{
    QString identifier;
    QString title;
    QString type;
    QString sandboxEngine;
    QString sandboxAppId;
    bool matchOnce = false;

    QVector<QPair<QString, QString>> properties;
    QVector<KeybindAction> actions;

    bool isComplex = false;
    bool dirty = false;
    bool isNew = false;
    void *xmlNodePtr = nullptr;

    QString propertyValue(const QString &name) const;
    void setProperty(const QString &name, const QString &value);
};

const QStringList &windowRulePropertyNames();
QVector<WindowRuleEntry> loadWindowRules();
void saveWindowRules(QVector<WindowRuleEntry> &rules, QVector<void *> &deletedNodes);
QString formatWindowRuleSummary(const WindowRuleEntry &rule);
