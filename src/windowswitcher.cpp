// SPDX-License-Identifier: GPL-2.0-only
#include "windowswitcher.h"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QSignalBlocker>
#include "./ui_windowswitcher.h"

WindowSwitcher::WindowSwitcher(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::pageWindowSwitcher)
{
    ui->setupUi(this);

    ui->osdStyle->addItem(tr("Classic"), QStringLiteral("classic"));
    ui->osdStyle->addItem(tr("Thumbnail"), QStringLiteral("thumbnail"));

    ui->osdOutput->addItem(tr("All outputs"), QStringLiteral("all"));
    ui->osdOutput->addItem(tr("Focused output"), QStringLiteral("focused"));

    ui->fieldsTable->setColumnCount(3);
    ui->fieldsTable->setHorizontalHeaderLabels({ tr("Content"), tr("Width"), tr("Format") });
    ui->fieldsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->fieldsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    auto dirtySlot = [this] { markDirty(); };
    connect(ui->preview, &QCheckBox::toggled, this, dirtySlot);
    connect(ui->outlines, &QCheckBox::toggled, this, dirtySlot);
    connect(ui->allWorkspaces, &QCheckBox::toggled, this, dirtySlot);
    connect(ui->unshade, &QCheckBox::toggled, this, dirtySlot);
    connect(ui->osdShow, &QCheckBox::toggled, this, [this](bool) {
        updateOsdEnabled();
        markDirty();
    });
    connect(ui->osdStyle, &QComboBox::currentIndexChanged, this, dirtySlot);
    connect(ui->osdOutput, &QComboBox::currentIndexChanged, this, dirtySlot);
    connect(ui->thumbnailLabelFormat, &QLineEdit::textChanged, this, dirtySlot);

    connect(ui->addFieldButton, &QPushButton::clicked, this, &WindowSwitcher::addField);
    connect(ui->editFieldButton, &QPushButton::clicked, this, &WindowSwitcher::editField);
    connect(ui->removeFieldButton, &QPushButton::clicked, this, &WindowSwitcher::removeField);
    connect(ui->moveFieldUpButton, &QPushButton::clicked, this, [this] { moveField(-1); });
    connect(ui->moveFieldDownButton, &QPushButton::clicked, this, [this] { moveField(1); });
    connect(ui->fieldsTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->fieldsTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editField(); });
}

WindowSwitcher::~WindowSwitcher()
{
    delete ui;
}

void WindowSwitcher::activate()
{
    m_loading = true;
    m_config = loadWindowSwitcherConfig();

    const QSignalBlocker b1(ui->preview);
    const QSignalBlocker b2(ui->outlines);
    const QSignalBlocker b3(ui->allWorkspaces);
    const QSignalBlocker b4(ui->unshade);
    const QSignalBlocker b5(ui->osdShow);
    const QSignalBlocker b6(ui->osdStyle);
    const QSignalBlocker b7(ui->osdOutput);
    const QSignalBlocker b8(ui->thumbnailLabelFormat);

    ui->preview->setChecked(m_config.preview);
    ui->outlines->setChecked(m_config.outlines);
    ui->allWorkspaces->setChecked(m_config.allWorkspaces);
    ui->unshade->setChecked(m_config.unshade);
    ui->osdShow->setChecked(m_config.osdShow);

    for (int i = 0; i < ui->osdStyle->count(); ++i) {
        if (!m_config.osdStyle.compare(ui->osdStyle->itemData(i).toString(),
                                       Qt::CaseInsensitive)) {
            ui->osdStyle->setCurrentIndex(i);
            break;
        }
    }
    for (int i = 0; i < ui->osdOutput->count(); ++i) {
        if (!m_config.osdOutput.compare(ui->osdOutput->itemData(i).toString(),
                                        Qt::CaseInsensitive)) {
            ui->osdOutput->setCurrentIndex(i);
            break;
        }
    }
    ui->thumbnailLabelFormat->setText(m_config.thumbnailLabelFormat);

    populateFieldsTable();
    m_loading = false;
    updateOsdEnabled();
    updateButtonStates();
}

void WindowSwitcher::updateOsdEnabled()
{
    const bool enabled = ui->osdShow->isChecked();
    ui->label_style->setEnabled(enabled);
    ui->osdStyle->setEnabled(enabled);
    ui->label_output->setEnabled(enabled);
    ui->osdOutput->setEnabled(enabled);
    ui->label_thumbFormat->setEnabled(enabled);
    ui->thumbnailLabelFormat->setEnabled(enabled);
}

void WindowSwitcher::populateFieldsTable()
{
    ui->fieldsTable->setRowCount(0);
    for (const SwitcherField &f : m_config.fields) {
        const int row = ui->fieldsTable->rowCount();
        ui->fieldsTable->insertRow(row);
        ui->fieldsTable->setItem(row, 0, new QTableWidgetItem(f.content));
        ui->fieldsTable->setItem(row, 1, new QTableWidgetItem(f.width));
        ui->fieldsTable->setItem(row, 2, new QTableWidgetItem(f.format));
    }
}

void WindowSwitcher::markDirty()
{
    if (!m_loading) {
        m_config.dirty = true;
    }
}

void WindowSwitcher::updateButtonStates()
{
    const int row = ui->fieldsTable->currentRow();
    const int count = ui->fieldsTable->rowCount();
    ui->editFieldButton->setEnabled(row >= 0);
    ui->removeFieldButton->setEnabled(row >= 0);
    ui->moveFieldUpButton->setEnabled(row > 0);
    ui->moveFieldDownButton->setEnabled(row >= 0 && row < count - 1);
}

bool WindowSwitcher::openFieldDialog(SwitcherField &field, bool isNew)
{
    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("Add Field") : tr("Edit Field"));
    dialog.setMinimumWidth(380);

    QFormLayout *form = new QFormLayout(&dialog);

    QComboBox *contentCombo = new QComboBox(&dialog);
    contentCombo->setEditable(true);
    contentCombo->addItems({ QStringLiteral("icon"), QStringLiteral("desktop_entry_name"),
                             QStringLiteral("title"), QStringLiteral("identifier"),
                             QStringLiteral("trimmed_identifier"), QStringLiteral("workspace"),
                             QStringLiteral("state"), QStringLiteral("type_short"),
                             QStringLiteral("output"), QStringLiteral("custom") });
    if (!field.content.isEmpty()) {
        contentCombo->setCurrentText(field.content);
    }

    QLineEdit *widthEdit = new QLineEdit(field.width.isEmpty() ? QStringLiteral("30%") : field.width,
                                         &dialog);
    QLineEdit *formatEdit = new QLineEdit(field.format, &dialog);
    formatEdit->setPlaceholderText(tr("Used when content is 'custom'"));

    form->addRow(tr("Content:"), contentCombo);
    form->addRow(tr("Width:"), widthEdit);
    form->addRow(tr("Format:"), formatEdit);

    QDialogButtonBox *buttons =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    field.content = contentCombo->currentText().trimmed();
    field.width = widthEdit->text().trimmed();
    field.format = formatEdit->text();
    return !field.content.isEmpty();
}

void WindowSwitcher::addField()
{
    SwitcherField f;
    if (!openFieldDialog(f, true)) {
        return;
    }
    m_config.fields.append(f);
    populateFieldsTable();
    ui->fieldsTable->selectRow(m_config.fields.size() - 1);
    markDirty();
    updateButtonStates();
}

void WindowSwitcher::editField()
{
    const int row = ui->fieldsTable->currentRow();
    if (row < 0 || row >= m_config.fields.size()) {
        return;
    }
    SwitcherField f = m_config.fields.at(row);
    if (!openFieldDialog(f, false)) {
        return;
    }
    m_config.fields[row] = f;
    populateFieldsTable();
    ui->fieldsTable->selectRow(row);
    markDirty();
}

void WindowSwitcher::removeField()
{
    const int row = ui->fieldsTable->currentRow();
    if (row < 0 || row >= m_config.fields.size()) {
        return;
    }
    m_config.fields.removeAt(row);
    populateFieldsTable();
    markDirty();
    updateButtonStates();
}

void WindowSwitcher::moveField(int delta)
{
    const int row = ui->fieldsTable->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= m_config.fields.size()) {
        return;
    }
    m_config.fields.swapItemsAt(row, target);
    populateFieldsTable();
    ui->fieldsTable->selectRow(target);
    markDirty();
    updateButtonStates();
}

void WindowSwitcher::onApply()
{
    if (!m_config.dirty) {
        return;
    }
    m_config.preview = ui->preview->isChecked();
    m_config.outlines = ui->outlines->isChecked();
    m_config.allWorkspaces = ui->allWorkspaces->isChecked();
    m_config.unshade = ui->unshade->isChecked();
    m_config.osdShow = ui->osdShow->isChecked();
    m_config.osdStyle = ui->osdStyle->currentData().toString();
    m_config.osdOutput = ui->osdOutput->currentData().toString();
    m_config.thumbnailLabelFormat = ui->thumbnailLabelFormat->text();
    saveWindowSwitcherConfig(m_config);
}
