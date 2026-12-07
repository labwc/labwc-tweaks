/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QDialog>
#include "mousebind.h"

class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;

class MousebindDialog : public QDialog
{
    Q_OBJECT

public:
    MousebindDialog(const MousebindEntry *initialEntry, QWidget *parent = nullptr);
    ~MousebindDialog() override;

    MousebindEntry result() const;

private:
    void updateTriggerSuggestions();
    void updateValidation();

    MousebindEntry m_baseEntry;
    QComboBox *m_contextCombo;
    QComboBox *m_eventCombo;
    QComboBox *m_triggerCombo;
    QComboBox *m_actionCombo;
    QLineEdit *m_paramsEdit;
    QLabel *m_complexLabel;
    QDialogButtonBox *m_buttons;
};
