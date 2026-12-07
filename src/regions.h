/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>
#include "regions-config.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageRegions;
}
QT_END_NAMESPACE

class Regions : public QWidget
{
    Q_OBJECT

public:
    explicit Regions(QWidget *parent = nullptr);
    ~Regions() override;

    void activate();
    void onApply();

private:
    void populateRegionsTable();
    void populateMarginsTable();
    void updateButtonStates();
    void addRegion();
    void editRegion();
    void removeRegion();
    void loadPresets();
    void addMargin();
    void editMargin();
    void removeMargin();
    bool openRegionDialog(SnapRegion &region, bool isNew);
    bool openMarginDialog(ScreenMargin &margin, bool isNew);

    Ui::pageRegions *ui;
    RegionsMarginsConfig m_config;
};
