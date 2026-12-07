// SPDX-License-Identifier: GPL-2.0-only
#include "mousebinds.h"
#include <QHeaderView>
#include <QSignalBlocker>
#include "mousebind-dialog.h"
#include "./ui_mousebinds.h"

Mousebinds::Mousebinds(QWidget *parent) : QWidget(parent), ui(new Ui::pageMousebinds)
{
    ui->setupUi(this);

    ui->contextFilter->addItem(tr("All contexts"), QString());
    for (const QString &ctx : mousebindContexts()) {
        ui->contextFilter->addItem(ctx, ctx);
    }

    ui->mousebindsTable->setColumnCount(5);
    ui->mousebindsTable->setHorizontalHeaderLabels(
            { tr("Context"), tr("Trigger"), tr("Event"), tr("Action"), tr("Details") });
    ui->mousebindsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->mousebindsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->mousebindsTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    ui->mousebindsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);

    connect(ui->doubleClickTime, &QSpinBox::valueChanged, this, [this](int val) {
        if (!m_loading) {
            m_config.doubleClickTime = val;
            m_config.doubleClickDirty = true;
        }
    });
    connect(ui->defaultMousebinds, &QCheckBox::toggled, this, [this](bool checked) {
        if (!m_loading) {
            m_config.hasDefault = checked;
            m_config.defaultDirty = true;
        }
    });
    connect(ui->contextFilter, &QComboBox::currentIndexChanged, this,
            [this](int) { applyFilter(); });
    connect(ui->searchEdit, &QLineEdit::textChanged, this,
            [this](const QString &) { applyFilter(); });

    connect(ui->addButton, &QPushButton::clicked, this, &Mousebinds::addBinding);
    connect(ui->editButton, &QPushButton::clicked, this, &Mousebinds::editBinding);
    connect(ui->removeButton, &QPushButton::clicked, this, &Mousebinds::removeBinding);
    connect(ui->mousebindsTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->mousebindsTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editBinding(); });
}

Mousebinds::~Mousebinds()
{
    delete ui;
}

void Mousebinds::activate()
{
    m_loading = true;
    m_config = loadMousebinds();
    m_deletedNodes.clear();

    const QSignalBlocker b1(ui->doubleClickTime);
    const QSignalBlocker b2(ui->defaultMousebinds);
    ui->doubleClickTime->setValue(m_config.doubleClickTime);
    ui->defaultMousebinds->setChecked(m_config.hasDefault);

    populateTable();
    m_loading = false;
    updateButtonStates();
}

void Mousebinds::populateTable()
{
    ui->mousebindsTable->setRowCount(0);
    for (const MousebindEntry &entry : m_config.entries) {
        const int row = ui->mousebindsTable->rowCount();
        ui->mousebindsTable->insertRow(row);
        ui->mousebindsTable->setItem(row, 0, new QTableWidgetItem(entry.context));
        ui->mousebindsTable->setItem(row, 1, new QTableWidgetItem(entry.triggerValue));
        ui->mousebindsTable->setItem(row, 2, new QTableWidgetItem(entry.actionType));
        ui->mousebindsTable->setItem(row, 3,
                                     new QTableWidgetItem(formatMousebindActionName(entry)));
        ui->mousebindsTable->setItem(row, 4, new QTableWidgetItem(formatMousebindDetails(entry)));
    }
    applyFilter();
}

void Mousebinds::applyFilter()
{
    const QString ctx = ui->contextFilter->currentData().toString();
    const QString needle = ui->searchEdit->text().trimmed();

    for (int row = 0; row < ui->mousebindsTable->rowCount(); ++row) {
        bool visible = true;
        if (!ctx.isEmpty()) {
            visible = !ui->mousebindsTable->item(row, 0)->text().compare(ctx, Qt::CaseInsensitive);
        }
        if (visible && !needle.isEmpty()) {
            bool match = false;
            for (int col = 0; col < ui->mousebindsTable->columnCount(); ++col) {
                if (ui->mousebindsTable->item(row, col)->text().contains(needle,
                                                                         Qt::CaseInsensitive)) {
                    match = true;
                    break;
                }
            }
            visible = match;
        }
        ui->mousebindsTable->setRowHidden(row, !visible);
    }
    const int cur = ui->mousebindsTable->currentRow();
    if (cur >= 0 && ui->mousebindsTable->isRowHidden(cur)) {
        ui->mousebindsTable->clearSelection();
        ui->mousebindsTable->setCurrentCell(-1, -1);
    }
    updateButtonStates();
}

void Mousebinds::updateButtonStates()
{
    const int row = ui->mousebindsTable->currentRow();
    const bool hasSelection = row >= 0 && !ui->mousebindsTable->isRowHidden(row);
    ui->editButton->setEnabled(hasSelection);
    ui->removeButton->setEnabled(hasSelection);
}

void Mousebinds::addBinding()
{
    MousebindDialog dlg(nullptr, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    MousebindEntry entry = dlg.result();
    entry.isNew = true;
    entry.dirty = true;
    m_config.entries.append(entry);
    populateTable();
    ui->mousebindsTable->selectRow(m_config.entries.size() - 1);
    updateButtonStates();
}

void Mousebinds::editBinding()
{
    const int row = ui->mousebindsTable->currentRow();
    if (row < 0 || row >= m_config.entries.size() || ui->mousebindsTable->isRowHidden(row)) {
        return;
    }
    MousebindDialog dlg(&m_config.entries[row], this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    MousebindEntry updated = dlg.result();
    updated.xmlNodePtr = m_config.entries[row].xmlNodePtr;
    updated.isNew = m_config.entries[row].isNew;
    updated.dirty = true;
    m_config.entries[row] = updated;
    populateTable();
    ui->mousebindsTable->selectRow(row);
}

void Mousebinds::removeBinding()
{
    const int row = ui->mousebindsTable->currentRow();
    if (row < 0 || row >= m_config.entries.size() || ui->mousebindsTable->isRowHidden(row)) {
        return;
    }
    if (!m_config.entries[row].isNew && m_config.entries[row].xmlNodePtr) {
        m_deletedNodes.append(m_config.entries[row].xmlNodePtr);
    }
    m_config.entries.removeAt(row);
    populateTable();
    updateButtonStates();
}

void Mousebinds::onApply()
{
    saveMousebinds(m_config, m_deletedNodes);
}
