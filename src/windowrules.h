/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QVector>
#include <QWidget>
#include "windowrule.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageWindowRules;
}
QT_END_NAMESPACE

class WindowRules : public QWidget
{
    Q_OBJECT

public:
    explicit WindowRules(QWidget *parent = nullptr);
    ~WindowRules() override;

    void activate();
    void onApply();

private:
    void populateTable();
    void applyFilter();
    void updateButtonStates();
    void addRule();
    void editRule();
    void removeRule();

    Ui::pageWindowRules *ui;
    QVector<WindowRuleEntry> m_rules;
    QVector<void *> m_deletedNodes;
};
