/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>
#include "tablet-config.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageTablet;
}
QT_END_NAMESPACE

class Tablet : public QWidget
{
    Q_OBJECT

public:
    explicit Tablet(QWidget *parent = nullptr);
    ~Tablet() override;

    void activate();
    void onApply();

private:
    void populateMapsTable();
    void updateButtonStates();
    void addMap();
    void editMap();
    void removeMap();
    bool openMapDialog(TabletButtonMap &map, bool isNew);

    Ui::pageTablet *ui;
    TabletConfig m_config;
    bool m_loading = false;
};
