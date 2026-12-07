// SPDX-License-Identifier: GPL-2.0-only
#include "regions.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include "./ui_regions.h"

static bool isValidPercent(const QString &value)
{
    QString trimmed = value.trimmed();
    if (trimmed.endsWith(QLatin1Char('%'))) {
        trimmed.chop(1);
    }
    if (trimmed.isEmpty()) {
        return false;
    }
    bool ok = false;
    const double num = trimmed.toDouble(&ok);
    return ok && num >= 0.0 && num <= 100.0;
}

static QString ensurePercent(const QString &value)
{
    QString trimmed = value.trimmed();
    if (!trimmed.isEmpty() && !trimmed.endsWith(QLatin1Char('%'))) {
        bool ok = false;
        trimmed.toDouble(&ok);
        if (ok) {
            trimmed += QLatin1Char('%');
        }
    }
    return trimmed;
}

Regions::Regions(QWidget *parent) : QWidget(parent), ui(new Ui::pageRegions)
{
    ui->setupUi(this);

    ui->regionsTable->setColumnCount(5);
    ui->regionsTable->setHorizontalHeaderLabels(
            { tr("Name"), tr("X"), tr("Y"), tr("Width"), tr("Height") });
    ui->regionsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);

    ui->marginsTable->setColumnCount(5);
    ui->marginsTable->setHorizontalHeaderLabels(
            { tr("Output"), tr("Top"), tr("Bottom"), tr("Left"), tr("Right") });
    ui->marginsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);

    connect(ui->addRegionButton, &QPushButton::clicked, this, &Regions::addRegion);
    connect(ui->editRegionButton, &QPushButton::clicked, this, &Regions::editRegion);
    connect(ui->removeRegionButton, &QPushButton::clicked, this, &Regions::removeRegion);
    connect(ui->loadPresetsButton, &QPushButton::clicked, this, &Regions::loadPresets);
    connect(ui->regionsTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->regionsTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editRegion(); });

    connect(ui->addMarginButton, &QPushButton::clicked, this, &Regions::addMargin);
    connect(ui->editMarginButton, &QPushButton::clicked, this, &Regions::editMargin);
    connect(ui->removeMarginButton, &QPushButton::clicked, this, &Regions::removeMargin);
    connect(ui->marginsTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->marginsTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editMargin(); });
}

Regions::~Regions()
{
    delete ui;
}

void Regions::activate()
{
    m_config = loadRegionsMarginsConfig();
    populateRegionsTable();
    populateMarginsTable();
    updateButtonStates();
}

void Regions::populateRegionsTable()
{
    ui->regionsTable->setRowCount(0);
    for (const SnapRegion &r : m_config.regions) {
        const int row = ui->regionsTable->rowCount();
        ui->regionsTable->insertRow(row);
        ui->regionsTable->setItem(row, 0, new QTableWidgetItem(r.name));
        ui->regionsTable->setItem(row, 1, new QTableWidgetItem(r.x));
        ui->regionsTable->setItem(row, 2, new QTableWidgetItem(r.y));
        ui->regionsTable->setItem(row, 3, new QTableWidgetItem(r.width));
        ui->regionsTable->setItem(row, 4, new QTableWidgetItem(r.height));
    }
}

void Regions::populateMarginsTable()
{
    ui->marginsTable->setRowCount(0);
    for (const ScreenMargin &m : m_config.margins) {
        const int row = ui->marginsTable->rowCount();
        ui->marginsTable->insertRow(row);
        ui->marginsTable->setItem(
                row, 0,
                new QTableWidgetItem(m.output.isEmpty() ? tr("All outputs") : m.output));
        ui->marginsTable->setItem(row, 1, new QTableWidgetItem(QString::number(m.top)));
        ui->marginsTable->setItem(row, 2, new QTableWidgetItem(QString::number(m.bottom)));
        ui->marginsTable->setItem(row, 3, new QTableWidgetItem(QString::number(m.left)));
        ui->marginsTable->setItem(row, 4, new QTableWidgetItem(QString::number(m.right)));
    }
}

void Regions::updateButtonStates()
{
    const bool hasRegion = ui->regionsTable->currentRow() >= 0;
    ui->editRegionButton->setEnabled(hasRegion);
    ui->removeRegionButton->setEnabled(hasRegion);

    const bool hasMargin = ui->marginsTable->currentRow() >= 0;
    ui->editMarginButton->setEnabled(hasMargin);
    ui->removeMarginButton->setEnabled(hasMargin);
}

bool Regions::openRegionDialog(SnapRegion &region, bool isNew)
{
    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("Add Snap Region") : tr("Edit Snap Region"));
    dialog.setMinimumWidth(340);

    QFormLayout *form = new QFormLayout(&dialog);
    QLineEdit *nameEdit = new QLineEdit(region.name, &dialog);
    QLineEdit *xEdit = new QLineEdit(region.x.isEmpty() ? QStringLiteral("0%") : region.x, &dialog);
    QLineEdit *yEdit = new QLineEdit(region.y.isEmpty() ? QStringLiteral("0%") : region.y, &dialog);
    QLineEdit *wEdit =
            new QLineEdit(region.width.isEmpty() ? QStringLiteral("50%") : region.width, &dialog);
    QLineEdit *hEdit =
            new QLineEdit(region.height.isEmpty() ? QStringLiteral("100%") : region.height, &dialog);

    form->addRow(tr("Name:"), nameEdit);
    form->addRow(tr("X (%):"), xEdit);
    form->addRow(tr("Y (%):"), yEdit);
    form->addRow(tr("Width (%):"), wEdit);
    form->addRow(tr("Height (%):"), hEdit);

    QDialogButtonBox *buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    auto updateOk = [&] {
        const bool valid = !nameEdit->text().trimmed().isEmpty() && isValidPercent(xEdit->text())
                && isValidPercent(yEdit->text()) && isValidPercent(wEdit->text())
                && isValidPercent(hEdit->text());
        buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
    };
    updateOk();
    connect(nameEdit, &QLineEdit::textChanged, &dialog, updateOk);
    connect(xEdit, &QLineEdit::textChanged, &dialog, updateOk);
    connect(yEdit, &QLineEdit::textChanged, &dialog, updateOk);
    connect(wEdit, &QLineEdit::textChanged, &dialog, updateOk);
    connect(hEdit, &QLineEdit::textChanged, &dialog, updateOk);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    region.name = nameEdit->text().trimmed();
    region.x = ensurePercent(xEdit->text());
    region.y = ensurePercent(yEdit->text());
    region.width = ensurePercent(wEdit->text());
    region.height = ensurePercent(hEdit->text());
    return !region.name.isEmpty();
}

bool Regions::openMarginDialog(ScreenMargin &margin, bool isNew)
{
    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("Add Screen Margin") : tr("Edit Screen Margin"));
    dialog.setMinimumWidth(340);

    QFormLayout *form = new QFormLayout(&dialog);
    QLineEdit *outputEdit = new QLineEdit(margin.output, &dialog);
    outputEdit->setPlaceholderText(tr("Leave empty for all outputs (e.g. HDMI-A-1)"));

    auto makeSpin = [&](int val) {
        QSpinBox *spin = new QSpinBox(&dialog);
        spin->setRange(0, 2000);
        spin->setSuffix(tr(" px"));
        spin->setValue(val);
        return spin;
    };
    QSpinBox *topSpin = makeSpin(margin.top);
    QSpinBox *bottomSpin = makeSpin(margin.bottom);
    QSpinBox *leftSpin = makeSpin(margin.left);
    QSpinBox *rightSpin = makeSpin(margin.right);

    form->addRow(tr("Output:"), outputEdit);
    form->addRow(tr("Top:"), topSpin);
    form->addRow(tr("Bottom:"), bottomSpin);
    form->addRow(tr("Left:"), leftSpin);
    form->addRow(tr("Right:"), rightSpin);

    QDialogButtonBox *buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    margin.output = outputEdit->text().trimmed();
    margin.top = topSpin->value();
    margin.bottom = bottomSpin->value();
    margin.left = leftSpin->value();
    margin.right = rightSpin->value();
    return true;
}

void Regions::addRegion()
{
    SnapRegion r;
    if (!openRegionDialog(r, true)) {
        return;
    }
    m_config.regions.append(r);
    m_config.regionsDirty = true;
    populateRegionsTable();
    ui->regionsTable->selectRow(m_config.regions.size() - 1);
    updateButtonStates();
}

void Regions::editRegion()
{
    const int row = ui->regionsTable->currentRow();
    if (row < 0 || row >= m_config.regions.size()) {
        return;
    }
    SnapRegion r = m_config.regions.at(row);
    if (!openRegionDialog(r, false)) {
        return;
    }
    m_config.regions[row] = r;
    m_config.regionsDirty = true;
    populateRegionsTable();
    ui->regionsTable->selectRow(row);
}

void Regions::removeRegion()
{
    const int row = ui->regionsTable->currentRow();
    if (row < 0 || row >= m_config.regions.size()) {
        return;
    }
    m_config.regions.removeAt(row);
    m_config.regionsDirty = true;
    populateRegionsTable();
    updateButtonStates();
}

void Regions::loadPresets()
{
    m_config.regions = defaultSnapRegions();
    m_config.regionsDirty = true;
    populateRegionsTable();
    updateButtonStates();
}

void Regions::addMargin()
{
    ScreenMargin m;
    if (!openMarginDialog(m, true)) {
        return;
    }
    m_config.margins.append(m);
    m_config.marginsDirty = true;
    populateMarginsTable();
    ui->marginsTable->selectRow(m_config.margins.size() - 1);
    updateButtonStates();
}

void Regions::editMargin()
{
    const int row = ui->marginsTable->currentRow();
    if (row < 0 || row >= m_config.margins.size()) {
        return;
    }
    ScreenMargin m = m_config.margins.at(row);
    if (!openMarginDialog(m, false)) {
        return;
    }
    m_config.margins[row] = m;
    m_config.marginsDirty = true;
    populateMarginsTable();
    ui->marginsTable->selectRow(row);
}

void Regions::removeMargin()
{
    const int row = ui->marginsTable->currentRow();
    if (row < 0 || row >= m_config.margins.size()) {
        return;
    }
    m_config.margins.removeAt(row);
    m_config.marginsDirty = true;
    populateMarginsTable();
    updateButtonStates();
}

void Regions::onApply()
{
    saveRegionsMarginsConfig(m_config);
}
