/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>
#include "desktops-config.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageDesktops;
}
QT_END_NAMESPACE

class Desktops : public QWidget
{
    Q_OBJECT

public:
    explicit Desktops(QWidget *parent = nullptr);
    ~Desktops() override;

    void activate();
    void onApply();

private:
    void syncModeUi();
    void updateButtonStates();
    void markDirty();
    void addWorkspace();
    void renameWorkspace();
    void removeWorkspace();
    void moveWorkspace(int delta);

    Ui::pageDesktops *ui;
    DesktopsConfig m_config;
    bool m_loading = false;
};
