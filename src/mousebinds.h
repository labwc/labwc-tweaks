/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QVector>
#include <QWidget>
#include "mousebind.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageMousebinds;
}
QT_END_NAMESPACE

class Mousebinds : public QWidget
{
    Q_OBJECT

public:
    explicit Mousebinds(QWidget *parent = nullptr);
    ~Mousebinds() override;

    void activate();
    void onApply();

private:
    void populateTable();
    void applyFilter();
    void updateButtonStates();
    void addBinding();
    void editBinding();
    void removeBinding();

    Ui::pageMousebinds *ui;
    MousebindsConfig m_config;
    QVector<void *> m_deletedNodes;
    bool m_loading = false;
};
