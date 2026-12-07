// SPDX-License-Identifier: GPL-2.0-only
#include "windowrules.h"
#include <QHeaderView>
#include "windowrule-dialog.h"
#include "./ui_windowrules.h"

WindowRules::WindowRules(QWidget *parent) : QWidget(parent), ui(new Ui::pageWindowRules)
{
    ui->setupUi(this);

    ui->rulesTable->setColumnCount(3);
    ui->rulesTable->setHorizontalHeaderLabels(
            { tr("Identifier"), tr("Title"), tr("Properties / Actions") });
    ui->rulesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->rulesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    connect(ui->searchEdit, &QLineEdit::textChanged, this, [this](const QString &) {
        applyFilter();
    });
    connect(ui->addButton, &QPushButton::clicked, this, &WindowRules::addRule);
    connect(ui->editButton, &QPushButton::clicked, this, &WindowRules::editRule);
    connect(ui->removeButton, &QPushButton::clicked, this, &WindowRules::removeRule);
    connect(ui->rulesTable, &QTableWidget::currentCellChanged, this,
            [this](int, int, int, int) { updateButtonStates(); });
    connect(ui->rulesTable, &QTableWidget::cellDoubleClicked, this,
            [this](int, int) { editRule(); });
}

WindowRules::~WindowRules()
{
    delete ui;
}

void WindowRules::activate()
{
    m_rules = loadWindowRules();
    m_deletedNodes.clear();
    populateTable();
    updateButtonStates();
}

void WindowRules::populateTable()
{
    ui->rulesTable->setRowCount(0);
    for (const WindowRuleEntry &rule : m_rules) {
        const int row = ui->rulesTable->rowCount();
        ui->rulesTable->insertRow(row);
        ui->rulesTable->setItem(row, 0, new QTableWidgetItem(rule.identifier));
        ui->rulesTable->setItem(row, 1, new QTableWidgetItem(rule.title));
        ui->rulesTable->setItem(row, 2, new QTableWidgetItem(formatWindowRuleSummary(rule)));
    }
    applyFilter();
}

void WindowRules::applyFilter()
{
    const QString needle = ui->searchEdit->text().trimmed();
    for (int row = 0; row < ui->rulesTable->rowCount(); ++row) {
        if (needle.isEmpty()) {
            ui->rulesTable->setRowHidden(row, false);
            continue;
        }
        bool match = false;
        for (int col = 0; col < ui->rulesTable->columnCount(); ++col) {
            if (ui->rulesTable->item(row, col)->text().contains(needle, Qt::CaseInsensitive)) {
                match = true;
                break;
            }
        }
        ui->rulesTable->setRowHidden(row, !match);
    }
    const int cur = ui->rulesTable->currentRow();
    if (cur >= 0 && ui->rulesTable->isRowHidden(cur)) {
        ui->rulesTable->clearSelection();
        ui->rulesTable->setCurrentCell(-1, -1);
    }
    updateButtonStates();
}

void WindowRules::updateButtonStates()
{
    const int row = ui->rulesTable->currentRow();
    const bool hasSelection = row >= 0 && !ui->rulesTable->isRowHidden(row);
    ui->editButton->setEnabled(hasSelection);
    ui->removeButton->setEnabled(hasSelection);
}

void WindowRules::addRule()
{
    WindowRuleDialog dlg(nullptr, this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    WindowRuleEntry rule = dlg.result();
    rule.isNew = true;
    rule.dirty = true;
    m_rules.append(rule);
    populateTable();
    ui->rulesTable->selectRow(m_rules.size() - 1);
    updateButtonStates();
}

void WindowRules::editRule()
{
    const int row = ui->rulesTable->currentRow();
    if (row < 0 || row >= m_rules.size() || ui->rulesTable->isRowHidden(row)) {
        return;
    }
    WindowRuleDialog dlg(&m_rules[row], this);
    if (dlg.exec() != QDialog::Accepted) {
        return;
    }
    WindowRuleEntry updated = dlg.result();
    updated.xmlNodePtr = m_rules[row].xmlNodePtr;
    updated.isNew = m_rules[row].isNew;
    updated.dirty = true;
    m_rules[row] = updated;
    populateTable();
    ui->rulesTable->selectRow(row);
}

void WindowRules::removeRule()
{
    const int row = ui->rulesTable->currentRow();
    if (row < 0 || row >= m_rules.size() || ui->rulesTable->isRowHidden(row)) {
        return;
    }
    if (!m_rules[row].isNew && m_rules[row].xmlNodePtr) {
        m_deletedNodes.append(m_rules[row].xmlNodePtr);
    }
    m_rules.removeAt(row);
    populateTable();
    updateButtonStates();
}

void WindowRules::onApply()
{
    saveWindowRules(m_rules, m_deletedNodes);
}
