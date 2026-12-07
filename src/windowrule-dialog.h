/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QDialog>
#include <QPair>
#include <QVector>
#include "windowrule.h"

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLineEdit;
class QPushButton;
class QTableWidget;

class WindowRuleDialog : public QDialog
{
    Q_OBJECT

public:
    WindowRuleDialog(const WindowRuleEntry *initialRule, QWidget *parent = nullptr);
    ~WindowRuleDialog() override;

    WindowRuleEntry result() const;

private:
    void populateActionsTable();
    void addAction();
    void removeAction();
    void updateValidation();

    WindowRuleEntry m_baseRule;
    QLineEdit *m_identifier;
    QLineEdit *m_title;
    QComboBox *m_type;
    QLineEdit *m_sandboxEngine;
    QLineEdit *m_sandboxAppId;
    QCheckBox *m_matchOnce;
    QVector<QPair<QString, QComboBox *>> m_propCombos;
    QTableWidget *m_actionsTable;
    QPushButton *m_addActionBtn;
    QPushButton *m_removeActionBtn;
    QDialogButtonBox *m_buttons;
};
