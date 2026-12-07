/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QAbstractTableModel>
#include <QVector>
#include "keybind.h"

class KeybindModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    enum Column {
        ColShortcut = 0,
        ColAction = 1,
        ColDetails = 2,
        ColCount = 3,
    };

    explicit KeybindModel(QObject *parent = nullptr);
    ~KeybindModel() override;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    void load();
    void apply();

    bool hasDefault() const;
    void setHasDefault(bool enabled);

    const KeybindEntry &entryAt(int row) const;
    void addEntry(KeybindEntry entry);
    void updateEntry(int row, KeybindEntry entry);
    void removeEntry(int row);
    int findDuplicateRow(const QString &key, int excludeRow = -1) const;

private:
    KeybindConfig m_config;
    QVector<void *> m_deletedNodes;
};
