// SPDX-License-Identifier: GPL-2.0-only
#include "keybindmodel.h"

KeybindModel::KeybindModel(QObject *parent) : QAbstractTableModel(parent)
{
}

KeybindModel::~KeybindModel() = default;

int KeybindModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return m_config.entries.size();
}

int KeybindModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return ColCount;
}

QVariant KeybindModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_config.entries.size()) {
        return QVariant();
    }

    const KeybindEntry &entry = m_config.entries.at(index.row());
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case ColShortcut:
            return entry.key;
        case ColAction:
            return formatActionName(entry);
        case ColDetails:
            return formatActionDetails(entry);
        default:
            return QVariant();
        }
    }

    return QVariant();
}

QVariant KeybindModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
        return QVariant();
    }
    switch (section) {
    case ColShortcut:
        return tr("Shortcut");
    case ColAction:
        return tr("Action");
    case ColDetails:
        return tr("Details");
    default:
        return QVariant();
    }
}

void KeybindModel::load()
{
    beginResetModel();
    m_config = loadKeybinds();
    m_deletedNodes.clear();
    endResetModel();
}

void KeybindModel::apply()
{
    saveKeybinds(m_config, m_deletedNodes);
}

bool KeybindModel::hasDefault() const
{
    return m_config.hasDefault;
}

void KeybindModel::setHasDefault(bool enabled)
{
    if (m_config.hasDefault == enabled) {
        return;
    }
    m_config.hasDefault = enabled;
    m_config.defaultDirty = true;
}

const KeybindEntry &KeybindModel::entryAt(int row) const
{
    static const KeybindEntry empty;
    if (row < 0 || row >= m_config.entries.size()) {
        return empty;
    }
    return m_config.entries.at(row);
}

void KeybindModel::addEntry(KeybindEntry entry)
{
    const int row = m_config.entries.size();
    entry.isNew = true;
    entry.dirty = true;
    entry.xmlNodePtr = nullptr;

    beginInsertRows(QModelIndex(), row, row);
    m_config.entries.append(entry);
    endInsertRows();
}

void KeybindModel::updateEntry(int row, KeybindEntry entry)
{
    if (row < 0 || row >= m_config.entries.size()) {
        return;
    }
    const KeybindEntry &existing = m_config.entries.at(row);
    entry.xmlNodePtr = existing.xmlNodePtr;
    entry.isNew = existing.isNew;
    entry.dirty = true;

    m_config.entries[row] = entry;
    emit dataChanged(index(row, 0), index(row, ColCount - 1));
}

void KeybindModel::removeEntry(int row)
{
    if (row < 0 || row >= m_config.entries.size()) {
        return;
    }
    const KeybindEntry &entry = m_config.entries.at(row);
    if (!entry.isNew && entry.xmlNodePtr) {
        m_deletedNodes.append(entry.xmlNodePtr);
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_config.entries.removeAt(row);
    endRemoveRows();
}

int KeybindModel::findDuplicateRow(const QString &key, int excludeRow) const
{
    const QString trimmed = key.trimmed();
    if (trimmed.isEmpty()) {
        return -1;
    }
    for (int i = 0; i < m_config.entries.size(); ++i) {
        if (i == excludeRow) {
            continue;
        }
        if (m_config.entries.at(i).key.trimmed() == trimmed) {
            return i;
        }
    }
    return -1;
}
