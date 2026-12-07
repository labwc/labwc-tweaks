/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>
#include "windowswitcher-config.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageWindowSwitcher;
}
QT_END_NAMESPACE

class WindowSwitcher : public QWidget
{
    Q_OBJECT

public:
    explicit WindowSwitcher(QWidget *parent = nullptr);
    ~WindowSwitcher() override;

    void activate();
    void onApply();

private:
    void populateFieldsTable();
    void updateOsdEnabled();
    void updateButtonStates();
    void markDirty();
    void addField();
    void editField();
    void removeField();
    void moveField(int delta);
    bool openFieldDialog(SwitcherField &field, bool isNew);

    Ui::pageWindowSwitcher *ui;
    WindowSwitcherConfig m_config;
    bool m_loading = false;
};
