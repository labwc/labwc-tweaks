// SPDX-License-Identifier: GPL-2.0-only
#include "shortcuts.h"
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSortFilterProxyModel>
#include "keybind-dialog.h"
#include "keybindmodel.h"
#include "./ui_shortcuts.h"

Shortcuts::Shortcuts(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::pageShortcuts)
    , m_model(new KeybindModel(this))
    , m_proxy(new QSortFilterProxyModel(this))
{
    ui->setupUi(this);

    m_proxy->setSourceModel(m_model);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);

    ui->shortcutsView->setModel(m_proxy);
    ui->shortcutsView->setSortingEnabled(false);
    ui->shortcutsView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    ui->shortcutsView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    ui->shortcutsView->horizontalHeader()->setStretchLastSection(true);

    connect(ui->searchEdit, &QLineEdit::textChanged, m_proxy,
            &QSortFilterProxyModel::setFilterFixedString);
    connect(ui->defaultKeybinds, &QCheckBox::toggled, m_model, &KeybindModel::setHasDefault);
    connect(ui->addButton, &QPushButton::clicked, this, &Shortcuts::addShortcut);
    connect(ui->editButton, &QPushButton::clicked, this, &Shortcuts::editSelectedShortcut);
    connect(ui->removeButton, &QPushButton::clicked, this, &Shortcuts::removeSelectedShortcut);
    connect(ui->shortcutsView, &QTableView::doubleClicked, this,
            [this](const QModelIndex &) { editSelectedShortcut(); });
    connect(ui->shortcutsView->selectionModel(), &QItemSelectionModel::selectionChanged, this,
            &Shortcuts::updateButtonStates);

    QShortcut *deleteShortcut = new QShortcut(QKeySequence(Qt::Key_Delete), ui->shortcutsView);
    deleteShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(deleteShortcut, &QShortcut::activated, this, &Shortcuts::removeSelectedShortcut);

    updateButtonStates();
}

Shortcuts::~Shortcuts()
{
    delete ui;
}

void Shortcuts::activate()
{
    m_model->load();

    const QSignalBlocker blocker(ui->defaultKeybinds);
    ui->defaultKeybinds->setChecked(m_model->hasDefault());

    ui->shortcutsView->resizeColumnToContents(KeybindModel::ColShortcut);
    ui->shortcutsView->resizeColumnToContents(KeybindModel::ColAction);
    updateButtonStates();
}

void Shortcuts::onApply()
{
    m_model->apply();
}

int Shortcuts::selectedSourceRow() const
{
    QItemSelectionModel *sel = ui->shortcutsView->selectionModel();
    if (!sel) {
        return -1;
    }
    const QModelIndexList rows = sel->selectedRows();
    if (rows.isEmpty()) {
        return -1;
    }
    const QModelIndex sourceIndex = m_proxy->mapToSource(rows.first());
    return sourceIndex.isValid() ? sourceIndex.row() : -1;
}

void Shortcuts::updateButtonStates()
{
    const bool hasSelection = selectedSourceRow() >= 0;
    ui->editButton->setEnabled(hasSelection);
    ui->removeButton->setEnabled(hasSelection);
}

void Shortcuts::addShortcut()
{
    KeybindDialog dialog(nullptr, m_model, -1, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_model->addEntry(dialog.result());
        const QModelIndex sourceIdx = m_model->index(m_model->rowCount() - 1, 0);
        const QModelIndex proxyIdx = m_proxy->mapFromSource(sourceIdx);
        if (proxyIdx.isValid()) {
            ui->shortcutsView->selectRow(proxyIdx.row());
            ui->shortcutsView->scrollTo(proxyIdx);
        }
        updateButtonStates();
    }
}

void Shortcuts::editSelectedShortcut()
{
    const int row = selectedSourceRow();
    if (row < 0) {
        return;
    }
    const KeybindEntry &current = m_model->entryAt(row);
    KeybindDialog dialog(&current, m_model, row, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_model->updateEntry(row, dialog.result());
    }
}

void Shortcuts::removeSelectedShortcut()
{
    const int row = selectedSourceRow();
    if (row < 0) {
        return;
    }
    m_model->removeEntry(row);
    updateButtonStates();
}
