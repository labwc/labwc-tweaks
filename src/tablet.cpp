// SPDX-License-Identifier: GPL-2.0-only
#include "tablet.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QSignalBlocker>
#include "./ui_tablet.h"

Tablet::Tablet(QWidget *parent) : QWidget(parent), ui(new Ui::pageTablet)
{
    ui->setupUi(this);

    ui->rotate->addItem(QStringLiteral("0°"), 0);
    ui->rotate->addItem(QStringLiteral("90°"), 90);
    ui->rotate->addItem(QStringLiteral("180°"), 180);
    ui->rotate->addItem(QStringLiteral("270°"), 270);

    ui->toolMotion->addItem(tr("Absolute"), QStringLiteral("absolute"));
    ui->toolMotion->addItem(tr("Relative"), QStringLiteral("relative"));

    ui->mapToOutput->setPlaceholderText(tr("Leave empty to span all outputs (e.g. HDMI-A-1)"));

    ui->mapsTable->setColumnCount(2);
    ui->mapsTable->setHorizontalHeaderLabels({ tr("Tablet / Stylus Button"), tr("Mouse Button") });
    ui->mapsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);

    auto markTablet = [this] {
        if (!m_loading) {
            m_config.tabletDirty = true;
        }
    };
    auto markTool = [this] {
        if (!m_loading) {
            m_config.toolDirty = true;
        }
    };

    connect(ui->rotate, &QComboBox::currentIndexChanged, this, markTablet);
    connect(ui->mapToOutput, &QLineEdit::textChanged, this, markTablet);
    connect(ui->mouseEmulation, &QCheckBox::toggled, this, markTablet);
    connect(ui->areaTop, &QDoubleSpinBox::valueChanged, this, markTablet);
    connect(ui->areaLeft, &QDoubleSpinBox::valueChanged, this, markTablet);
    connect(ui->areaWidth, &QDoubleSpinBox::valueChanged, this, markTablet);
    connect(ui->areaHeight, &QDoubleSpinBox::valueChanged, this, markTablet);

    connect(ui->toolMotion, &QComboBox::currentIndexChanged, this, [this, markTool] {
        const bool rel = ui->toolMotion->currentData().toString() == QStringLiteral("relative");
        ui->relativeMotionSensitivity->setEnabled(rel);
        markTool();
    });
    connect(ui->relativeMotionSensitivity, &QDoubleSpinBox::valueChanged, this, markTool);

    connect(ui->addMapButton, &QPushButton::clicked, this, &Tablet::addMap);
    connect(ui->editMapButton, &QPushButton::clicked, this, &Tablet::editMap);
    connect(ui->removeMapButton, &QPushButton::clicked, this, &Tablet::removeMap);
    connect(ui->mapsTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->mapsTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editMap(); });
}

Tablet::~Tablet()
{
    delete ui;
}

void Tablet::activate()
{
    m_loading = true;
    m_config = loadTabletConfig();

    const QSignalBlocker b1(ui->rotate);
    const QSignalBlocker b2(ui->mapToOutput);
    const QSignalBlocker b3(ui->mouseEmulation);
    const QSignalBlocker b4(ui->areaTop);
    const QSignalBlocker b5(ui->areaLeft);
    const QSignalBlocker b6(ui->areaWidth);
    const QSignalBlocker b7(ui->areaHeight);
    const QSignalBlocker b8(ui->toolMotion);
    const QSignalBlocker b9(ui->relativeMotionSensitivity);

    const int rotIdx = ui->rotate->findData(m_config.rotate);
    ui->rotate->setCurrentIndex(rotIdx >= 0 ? rotIdx : 0);
    ui->mapToOutput->setText(m_config.mapToOutput);
    ui->mouseEmulation->setChecked(m_config.mouseEmulation);
    ui->areaTop->setValue(m_config.areaTop);
    ui->areaLeft->setValue(m_config.areaLeft);
    ui->areaWidth->setValue(m_config.areaWidth);
    ui->areaHeight->setValue(m_config.areaHeight);

    for (int i = 0; i < ui->toolMotion->count(); ++i) {
        if (!m_config.toolMotion.compare(ui->toolMotion->itemData(i).toString(),
                                         Qt::CaseInsensitive)) {
            ui->toolMotion->setCurrentIndex(i);
            break;
        }
    }
    ui->relativeMotionSensitivity->setValue(m_config.relativeMotionSensitivity);
    ui->relativeMotionSensitivity->setEnabled(
            ui->toolMotion->currentData().toString() == QStringLiteral("relative"));

    populateMapsTable();
    m_loading = false;
    updateButtonStates();
}

void Tablet::populateMapsTable()
{
    ui->mapsTable->setRowCount(0);
    for (const TabletButtonMap &m : m_config.maps) {
        const int row = ui->mapsTable->rowCount();
        ui->mapsTable->insertRow(row);
        ui->mapsTable->setItem(row, 0, new QTableWidgetItem(m.button));
        ui->mapsTable->setItem(row, 1, new QTableWidgetItem(m.to));
    }
}

void Tablet::updateButtonStates()
{
    const bool hasSelection = ui->mapsTable->currentRow() >= 0;
    ui->editMapButton->setEnabled(hasSelection);
    ui->removeMapButton->setEnabled(hasSelection);
}

bool Tablet::openMapDialog(TabletButtonMap &map, bool isNew)
{
    QDialog dlg(this);
    dlg.setWindowTitle(isNew ? tr("Add Button Mapping") : tr("Edit Button Mapping"));
    dlg.setMinimumWidth(340);

    QFormLayout *form = new QFormLayout(&dlg);
    QComboBox *btnCombo = new QComboBox(&dlg);
    btnCombo->setEditable(true);
    btnCombo->addItems({ QStringLiteral("Tip"), QStringLiteral("Stylus"),
                         QStringLiteral("Stylus2"), QStringLiteral("Stylus3"),
                         QStringLiteral("Pad"), QStringLiteral("Pad2"), QStringLiteral("Pad3") });
    if (!map.button.isEmpty()) {
        btnCombo->setCurrentText(map.button);
    }

    QComboBox *toCombo = new QComboBox(&dlg);
    toCombo->setEditable(true);
    toCombo->addItems({ QStringLiteral("Left"), QStringLiteral("Right"), QStringLiteral("Middle"),
                        QStringLiteral("Side"), QStringLiteral("Extra"), QStringLiteral("Task") });
    if (!map.to.isEmpty()) {
        toCombo->setCurrentText(map.to);
    }

    form->addRow(tr("Tablet button:"), btnCombo);
    form->addRow(tr("Mouse button:"), toCombo);

    QDialogButtonBox *btns =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) {
        return false;
    }

    map.button = btnCombo->currentText().trimmed();
    map.to = toCombo->currentText().trimmed();
    return !map.button.isEmpty() && !map.to.isEmpty();
}

void Tablet::addMap()
{
    TabletButtonMap m;
    if (!openMapDialog(m, true)) {
        return;
    }
    m_config.maps.append(m);
    m_config.tabletDirty = true;
    populateMapsTable();
    ui->mapsTable->selectRow(m_config.maps.size() - 1);
    updateButtonStates();
}

void Tablet::editMap()
{
    const int row = ui->mapsTable->currentRow();
    if (row < 0 || row >= m_config.maps.size()) {
        return;
    }
    TabletButtonMap m = m_config.maps.at(row);
    if (!openMapDialog(m, false)) {
        return;
    }
    m_config.maps[row] = m;
    m_config.tabletDirty = true;
    populateMapsTable();
    ui->mapsTable->selectRow(row);
}

void Tablet::removeMap()
{
    const int row = ui->mapsTable->currentRow();
    if (row < 0 || row >= m_config.maps.size()) {
        return;
    }
    m_config.maps.removeAt(row);
    m_config.tabletDirty = true;
    populateMapsTable();
    updateButtonStates();
}

void Tablet::onApply()
{
    m_config.rotate = ui->rotate->currentData().toInt();
    m_config.mapToOutput = ui->mapToOutput->text().trimmed();
    m_config.mouseEmulation = ui->mouseEmulation->isChecked();
    m_config.areaTop = ui->areaTop->value();
    m_config.areaLeft = ui->areaLeft->value();
    m_config.areaWidth = ui->areaWidth->value();
    m_config.areaHeight = ui->areaHeight->value();
    m_config.toolMotion = ui->toolMotion->currentData().toString();
    m_config.relativeMotionSensitivity = ui->relativeMotionSensitivity->value();
    saveTabletConfig(m_config);
}
