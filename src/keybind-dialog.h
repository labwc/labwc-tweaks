/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QDialog>
#include "keybind.h"

class KeybindModel;
class KeybindRecorder;
class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class QTableWidget;

class KeybindDialog : public QDialog
{
    Q_OBJECT

public:
    KeybindDialog(const KeybindEntry *initialEntry, const KeybindModel *model, int editRow,
                  QWidget *parent = nullptr);
    ~KeybindDialog() override;

    KeybindEntry result() const;

private:
    void setupActionPages();
    void loadFromEntry(const KeybindEntry &entry);
    void onActionChanged();
    void updateValidation();
    int pageIndexForAction(const QString &actionName) const;
    bool isCustomSelected() const;
    QString selectedActionName() const;

    const KeybindModel *m_model;
    int m_editRow;
    KeybindEntry m_baseEntry;

    KeybindRecorder *m_recorder;
    QLabel *m_warningLabel;
    QCheckBox *m_onReleaseCheck;
    QLabel *m_complexInfoLabel;
    QComboBox *m_actionCombo;
    QStackedWidget *m_paramStack;

    // Execute page
    QLineEdit *m_execCommand;
    QPushButton *m_execBrowseBtn;

    // Edge page (SnapToEdge, MoveToEdge, GrowToEdge, ShrinkToEdge)
    QComboBox *m_edgeDirection;
    QCheckBox *m_edgeCombine;

    // Region page (SnapToRegion)
    QLineEdit *m_regionEdit;

    // Desktop page (GoToDesktop, SendToDesktop)
    QComboBox *m_desktopTo;
    QCheckBox *m_desktopWrap;
    QCheckBox *m_desktopFollow;

    // Menu page (ShowMenu)
    QComboBox *m_menuName;
    QCheckBox *m_menuAtCursor;

    // Custom params page
    QLineEdit *m_customActionName;
    QTableWidget *m_customTable;
    QPushButton *m_customAddBtn;
    QPushButton *m_customRemoveBtn;

    QDialogButtonBox *m_buttons;
};
