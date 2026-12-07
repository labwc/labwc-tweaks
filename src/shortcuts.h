/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>

class KeybindModel;
class QSortFilterProxyModel;

QT_BEGIN_NAMESPACE
namespace Ui {
class pageShortcuts;
}
QT_END_NAMESPACE

class Shortcuts : public QWidget
{
    Q_OBJECT

public:
    explicit Shortcuts(QWidget *parent = nullptr);
    ~Shortcuts() override;

    void activate();
    void onApply();

private slots:
    void addShortcut();
    void editSelectedShortcut();
    void removeSelectedShortcut();
    void updateButtonStates();

private:
    int selectedSourceRow() const;

    Ui::pageShortcuts *ui;
    KeybindModel *m_model;
    QSortFilterProxyModel *m_proxy;
};
