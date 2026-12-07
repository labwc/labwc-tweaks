// SPDX-License-Identifier: GPL-2.0-only
#include "desktops.h"
#include <QInputDialog>
#include <QSignalBlocker>
#include "./ui_desktops.h"

Desktops::Desktops(QWidget *parent) : QWidget(parent), ui(new Ui::pageDesktops)
{
    ui->setupUi(this);
    ui->popupTime->setToolTip(tr("Set to 0 to disable the workspace switch OSD"));

    connect(ui->popupTime, &QSpinBox::valueChanged, this, [this](int) { markDirty(); });
    connect(ui->modeNamed, &QRadioButton::toggled, this, [this](bool) {
        syncModeUi();
        markDirty();
    });
    connect(ui->workspaceNumber, &QSpinBox::valueChanged, this, [this](int) { markDirty(); });
    connect(ui->workspacePrefix, &QLineEdit::textChanged, this,
            [this](const QString &) { markDirty(); });

    connect(ui->addNameButton, &QPushButton::clicked, this, &Desktops::addWorkspace);
    connect(ui->renameNameButton, &QPushButton::clicked, this, &Desktops::renameWorkspace);
    connect(ui->removeNameButton, &QPushButton::clicked, this, &Desktops::removeWorkspace);
    connect(ui->moveUpButton, &QPushButton::clicked, this, [this] { moveWorkspace(-1); });
    connect(ui->moveDownButton, &QPushButton::clicked, this, [this] { moveWorkspace(1); });
    connect(ui->namesList, &QListWidget::currentRowChanged, this,
            [this](int) { updateButtonStates(); });
    connect(ui->namesList, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *) { renameWorkspace(); });
}

Desktops::~Desktops()
{
    delete ui;
}

void Desktops::activate()
{
    m_loading = true;
    m_config = loadDesktopsConfig();

    const QSignalBlocker b1(ui->popupTime);
    const QSignalBlocker b2(ui->modeNamed);
    const QSignalBlocker b3(ui->modeNumbered);
    const QSignalBlocker b4(ui->workspaceNumber);
    const QSignalBlocker b5(ui->workspacePrefix);
    const QSignalBlocker b6(ui->namesList);

    ui->popupTime->setValue(m_config.popupTime);
    ui->modeNamed->setChecked(m_config.useNames);
    ui->modeNumbered->setChecked(!m_config.useNames);
    ui->workspaceNumber->setValue(qMax(1, m_config.number));
    ui->workspacePrefix->setText(m_config.prefix);

    ui->namesList->clear();
    if (m_config.names.isEmpty()) {
        ui->namesList->addItem(QStringLiteral("Default"));
    } else {
        ui->namesList->addItems(m_config.names);
    }

    m_loading = false;
    syncModeUi();
    updateButtonStates();
}

void Desktops::markDirty()
{
    if (!m_loading) {
        m_config.dirty = true;
    }
}

void Desktops::syncModeUi()
{
    const bool named = ui->modeNamed->isChecked();
    ui->namedContainer->setVisible(named);
    ui->numberedContainer->setVisible(!named);
}

void Desktops::updateButtonStates()
{
    const int row = ui->namesList->currentRow();
    const int count = ui->namesList->count();
    ui->renameNameButton->setEnabled(row >= 0);
    ui->removeNameButton->setEnabled(row >= 0 && count > 1);
    ui->moveUpButton->setEnabled(row > 0);
    ui->moveDownButton->setEnabled(row >= 0 && row < count - 1);
}

void Desktops::addWorkspace()
{
    bool ok = false;
    const QString name = QInputDialog::getText(
            this, tr("Add Workspace"), tr("Workspace name:"), QLineEdit::Normal,
            tr("Workspace %1").arg(ui->namesList->count() + 1), &ok);
    if (!ok || name.trimmed().isEmpty()) {
        return;
    }
    ui->namesList->addItem(name.trimmed());
    ui->namesList->setCurrentRow(ui->namesList->count() - 1);
    markDirty();
    updateButtonStates();
}

void Desktops::renameWorkspace()
{
    QListWidgetItem *item = ui->namesList->currentItem();
    if (!item) {
        return;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(this, tr("Rename Workspace"), tr("Workspace name:"),
                                               QLineEdit::Normal, item->text(), &ok);
    if (!ok || name.trimmed().isEmpty()) {
        return;
    }
    item->setText(name.trimmed());
    markDirty();
}

void Desktops::removeWorkspace()
{
    const int row = ui->namesList->currentRow();
    if (row < 0 || ui->namesList->count() <= 1) {
        return;
    }
    delete ui->namesList->takeItem(row);
    markDirty();
    updateButtonStates();
}

void Desktops::moveWorkspace(int delta)
{
    const int row = ui->namesList->currentRow();
    const int target = row + delta;
    if (row < 0 || target < 0 || target >= ui->namesList->count()) {
        return;
    }
    QListWidgetItem *item = ui->namesList->takeItem(row);
    ui->namesList->insertItem(target, item);
    ui->namesList->setCurrentRow(target);
    markDirty();
    updateButtonStates();
}

void Desktops::onApply()
{
    if (!m_config.dirty) {
        return;
    }
    m_config.popupTime = ui->popupTime->value();
    m_config.useNames = ui->modeNamed->isChecked();
    m_config.number = ui->workspaceNumber->value();
    m_config.prefix = ui->workspacePrefix->text().trimmed();
    m_config.names.clear();
    for (int i = 0; i < ui->namesList->count(); ++i) {
        m_config.names.append(ui->namesList->item(i)->text());
    }
    saveDesktopsConfig(m_config);
}
