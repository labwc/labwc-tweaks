// SPDX-License-Identifier: GPL-2.0-only
#include "keybind-dialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include "keybind-recorder.h"
#include "keybindmodel.h"

namespace {
enum ParamPage {
    PageExecute = 0,
    PageEdge = 1,
    PageRegion = 2,
    PageDesktop = 3,
    PageMenu = 4,
    PageEmpty = 5,
    PageCustom = 6,
};

const QStringList &knownActions()
{
    static const QStringList actions = {
        QStringLiteral("Execute"),
        QStringLiteral("Close"),
        QStringLiteral("Iconify"),
        QStringLiteral("ToggleMaximize"),
        QStringLiteral("Maximize"),
        QStringLiteral("Unmaximize"),
        QStringLiteral("ToggleFullscreen"),
        QStringLiteral("ToggleDecorations"),
        QStringLiteral("ToggleAlwaysOnTop"),
        QStringLiteral("ToggleAlwaysOnBottom"),
        QStringLiteral("ToggleOmnipresent"),
        QStringLiteral("ToggleShade"),
        QStringLiteral("Raise"),
        QStringLiteral("Lower"),
        QStringLiteral("Focus"),
        QStringLiteral("Move"),
        QStringLiteral("Resize"),
        QStringLiteral("Kill"),
        QStringLiteral("NextWindow"),
        QStringLiteral("PreviousWindow"),
        QStringLiteral("SnapToEdge"),
        QStringLiteral("SnapToRegion"),
        QStringLiteral("MoveToEdge"),
        QStringLiteral("GrowToEdge"),
        QStringLiteral("ShrinkToEdge"),
        QStringLiteral("GoToDesktop"),
        QStringLiteral("SendToDesktop"),
        QStringLiteral("ToggleShowDesktop"),
        QStringLiteral("ShowMenu"),
        QStringLiteral("Reconfigure"),
        QStringLiteral("Exit"),
        QStringLiteral("ToggleKeybinds"),
    };
    return actions;
}

bool isParameterlessAction(const QString &actionName)
{
    static const QStringList list = {
        QStringLiteral("Close"),
        QStringLiteral("Iconify"),
        QStringLiteral("ToggleMaximize"),
        QStringLiteral("Maximize"),
        QStringLiteral("Unmaximize"),
        QStringLiteral("ToggleFullscreen"),
        QStringLiteral("ToggleDecorations"),
        QStringLiteral("ToggleAlwaysOnTop"),
        QStringLiteral("ToggleAlwaysOnBottom"),
        QStringLiteral("ToggleOmnipresent"),
        QStringLiteral("ToggleShade"),
        QStringLiteral("Raise"),
        QStringLiteral("Lower"),
        QStringLiteral("Focus"),
        QStringLiteral("Move"),
        QStringLiteral("Resize"),
        QStringLiteral("Kill"),
        QStringLiteral("NextWindow"),
        QStringLiteral("PreviousWindow"),
        QStringLiteral("ToggleShowDesktop"),
        QStringLiteral("Reconfigure"),
        QStringLiteral("Exit"),
        QStringLiteral("ToggleKeybinds"),
    };
    for (const QString &item : list) {
        if (!item.compare(actionName, Qt::CaseInsensitive)) {
            return true;
        }
    }
    return false;
}
} // namespace

KeybindDialog::KeybindDialog(const KeybindEntry *initialEntry, const KeybindModel *model,
                             int editRow, QWidget *parent)
    : QDialog(parent)
    , m_model(model)
    , m_editRow(editRow)
{
    setWindowTitle(initialEntry ? tr("Edit Shortcut") : tr("Add Shortcut"));
    setMinimumWidth(460);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QFormLayout *form = new QFormLayout();
    m_recorder = new KeybindRecorder(this);
    form->addRow(tr("Shortcut:"), m_recorder);

    m_warningLabel = new QLabel(this);
    m_warningLabel->setWordWrap(true);
    m_warningLabel->setStyleSheet(QStringLiteral("color: #c05600;"));
    m_warningLabel->hide();
    form->addRow(QString(), m_warningLabel);

    m_onReleaseCheck = new QCheckBox(tr("Trigger on key release (onRelease)"), this);
    form->addRow(QString(), m_onReleaseCheck);

    m_complexInfoLabel = new QLabel(
            tr("This shortcut uses multiple or nested actions. Only the key combination can be "
               "changed here; the underlying XML actions will be preserved intact."),
            this);
    m_complexInfoLabel->setWordWrap(true);
    m_complexInfoLabel->hide();
    form->addRow(QString(), m_complexInfoLabel);

    m_actionCombo = new QComboBox(this);
    m_actionCombo->setEditable(false);
    for (const QString &action : knownActions()) {
        m_actionCombo->addItem(action, action);
    }
    m_actionCombo->addItem(tr("Custom..."), QStringLiteral("__custom__"));
    form->addRow(tr("Action:"), m_actionCombo);

    mainLayout->addLayout(form);

    setupActionPages();
    mainLayout->addWidget(m_paramStack);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_recorder, &KeybindRecorder::keyChanged, this, &KeybindDialog::updateValidation);
    connect(m_actionCombo, &QComboBox::currentIndexChanged, this,
            [this](int) { onActionChanged(); });
    connect(m_execCommand, &QLineEdit::textChanged, this, &KeybindDialog::updateValidation);
    connect(m_regionEdit, &QLineEdit::textChanged, this, &KeybindDialog::updateValidation);
    connect(m_desktopTo, &QComboBox::currentTextChanged, this, &KeybindDialog::updateValidation);
    connect(m_menuName, &QComboBox::currentTextChanged, this, &KeybindDialog::updateValidation);
    connect(m_customActionName, &QLineEdit::textChanged, this, &KeybindDialog::updateValidation);

    if (initialEntry) {
        m_baseEntry = *initialEntry;
        loadFromEntry(*initialEntry);
    } else {
        onActionChanged();
    }

    updateValidation();
}

KeybindDialog::~KeybindDialog() = default;

void KeybindDialog::setupActionPages()
{
    m_paramStack = new QStackedWidget(this);

    // PageExecute
    {
        QWidget *page = new QWidget(this);
        QFormLayout *layout = new QFormLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        QHBoxLayout *cmdRow = new QHBoxLayout();
        m_execCommand = new QLineEdit(page);
        m_execCommand->setPlaceholderText(tr("e.g. foot, lxqt-runner"));
        m_execBrowseBtn = new QPushButton(tr("Browse..."), page);
        cmdRow->addWidget(m_execCommand, 1);
        cmdRow->addWidget(m_execBrowseBtn);

        layout->addRow(tr("Command:"), cmdRow);
        connect(m_execBrowseBtn, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getOpenFileName(
                    this, tr("Select Executable"), QStringLiteral("/usr/bin"));
            if (!file.isEmpty()) {
                m_execCommand->setText(file);
            }
        });
        m_paramStack->addWidget(page);
    }

    // PageEdge
    {
        QWidget *page = new QWidget(this);
        QFormLayout *layout = new QFormLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        m_edgeDirection = new QComboBox(page);
        m_edgeDirection->addItems({ QStringLiteral("left"), QStringLiteral("right"),
                                    QStringLiteral("up"), QStringLiteral("down"),
                                    QStringLiteral("top-left"), QStringLiteral("top-right"),
                                    QStringLiteral("bottom-left"),
                                    QStringLiteral("bottom-right") });
        m_edgeCombine = new QCheckBox(tr("Combine edges when snapping"), page);
        layout->addRow(tr("Direction:"), m_edgeDirection);
        layout->addRow(QString(), m_edgeCombine);
        m_paramStack->addWidget(page);
    }

    // PageRegion
    {
        QWidget *page = new QWidget(this);
        QFormLayout *layout = new QFormLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        m_regionEdit = new QLineEdit(page);
        m_regionEdit->setPlaceholderText(tr("e.g. top-left"));
        layout->addRow(tr("Region:"), m_regionEdit);
        m_paramStack->addWidget(page);
    }

    // PageDesktop
    {
        QWidget *page = new QWidget(this);
        QFormLayout *layout = new QFormLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        m_desktopTo = new QComboBox(page);
        m_desktopTo->setEditable(true);
        m_desktopTo->addItems({ QStringLiteral("left"), QStringLiteral("right"),
                                QStringLiteral("last"), QStringLiteral("1"), QStringLiteral("2"),
                                QStringLiteral("3"), QStringLiteral("4") });
        m_desktopWrap = new QCheckBox(tr("Wrap around workspaces"), page);
        m_desktopWrap->setChecked(true);
        m_desktopFollow = new QCheckBox(tr("Follow window to destination"), page);
        m_desktopFollow->setChecked(true);

        layout->addRow(tr("Destination:"), m_desktopTo);
        layout->addRow(QString(), m_desktopWrap);
        layout->addRow(QString(), m_desktopFollow);
        m_paramStack->addWidget(page);
    }

    // PageMenu
    {
        QWidget *page = new QWidget(this);
        QFormLayout *layout = new QFormLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        m_menuName = new QComboBox(page);
        m_menuName->setEditable(true);
        m_menuName->addItems(
                { QStringLiteral("root-menu"), QStringLiteral("client-menu") });
        m_menuAtCursor = new QCheckBox(tr("Open at cursor position"), page);
        m_menuAtCursor->setChecked(true);

        layout->addRow(tr("Menu:"), m_menuName);
        layout->addRow(QString(), m_menuAtCursor);
        m_paramStack->addWidget(page);
    }

    // PageEmpty
    {
        QWidget *page = new QWidget(this);
        m_paramStack->addWidget(page);
    }

    // PageCustom
    {
        QWidget *page = new QWidget(this);
        QVBoxLayout *layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);

        QFormLayout *nameForm = new QFormLayout();
        nameForm->setContentsMargins(0, 0, 0, 0);
        m_customActionName = new QLineEdit(page);
        m_customActionName->setPlaceholderText(tr("e.g. WarpCursor"));
        nameForm->addRow(tr("Action name:"), m_customActionName);
        layout->addLayout(nameForm);

        m_customTable = new QTableWidget(0, 2, page);
        m_customTable->setHorizontalHeaderLabels({ tr("Attribute"), tr("Value") });
        m_customTable->horizontalHeader()->setStretchLastSection(true);
        m_customTable->verticalHeader()->hide();
        layout->addWidget(m_customTable);

        QHBoxLayout *btnRow = new QHBoxLayout();
        m_customAddBtn = new QPushButton(tr("Add Parameter"), page);
        m_customRemoveBtn = new QPushButton(tr("Remove Parameter"), page);
        btnRow->addWidget(m_customAddBtn);
        btnRow->addWidget(m_customRemoveBtn);
        btnRow->addStretch();
        layout->addLayout(btnRow);

        connect(m_customAddBtn, &QPushButton::clicked, this, [this] {
            const int row = m_customTable->rowCount();
            m_customTable->insertRow(row);
            m_customTable->setItem(row, 0, new QTableWidgetItem());
            m_customTable->setItem(row, 1, new QTableWidgetItem());
            m_customTable->editItem(m_customTable->item(row, 0));
        });
        connect(m_customRemoveBtn, &QPushButton::clicked, this, [this] {
            const int row = m_customTable->currentRow();
            if (row >= 0) {
                m_customTable->removeRow(row);
            }
        });

        m_paramStack->addWidget(page);
    }
}

bool KeybindDialog::isCustomSelected() const
{
    return m_actionCombo->currentData().toString() == QStringLiteral("__custom__");
}

QString KeybindDialog::selectedActionName() const
{
    if (isCustomSelected()) {
        return m_customActionName->text().trimmed();
    }
    return m_actionCombo->currentData().toString();
}

int KeybindDialog::pageIndexForAction(const QString &actionName) const
{
    if (isCustomSelected()) {
        return PageCustom;
    }
    if (!actionName.compare(QStringLiteral("Execute"), Qt::CaseInsensitive)) {
        return PageExecute;
    }
    if (!actionName.compare(QStringLiteral("SnapToEdge"), Qt::CaseInsensitive)
        || !actionName.compare(QStringLiteral("MoveToEdge"), Qt::CaseInsensitive)
        || !actionName.compare(QStringLiteral("GrowToEdge"), Qt::CaseInsensitive)
        || !actionName.compare(QStringLiteral("ShrinkToEdge"), Qt::CaseInsensitive)) {
        return PageEdge;
    }
    if (!actionName.compare(QStringLiteral("SnapToRegion"), Qt::CaseInsensitive)) {
        return PageRegion;
    }
    if (!actionName.compare(QStringLiteral("GoToDesktop"), Qt::CaseInsensitive)
        || !actionName.compare(QStringLiteral("SendToDesktop"), Qt::CaseInsensitive)) {
        return PageDesktop;
    }
    if (!actionName.compare(QStringLiteral("ShowMenu"), Qt::CaseInsensitive)) {
        return PageMenu;
    }
    if (isParameterlessAction(actionName)) {
        return PageEmpty;
    }
    return PageCustom;
}

void KeybindDialog::loadFromEntry(const KeybindEntry &entry)
{
    m_recorder->setKey(entry.key);

    const QString onRel = entry.extraAttrValue(QStringLiteral("onRelease"));
    m_onReleaseCheck->setChecked(!onRel.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
                                 || !onRel.compare(QStringLiteral("true"), Qt::CaseInsensitive));

    if (entry.isComplex) {
        m_complexInfoLabel->show();
        m_actionCombo->setEnabled(false);
        m_paramStack->setCurrentIndex(PageEmpty);
        m_paramStack->setEnabled(false);
        return;
    }

    if (entry.actions.isEmpty()) {
        onActionChanged();
        return;
    }

    const KeybindAction &action = entry.actions[0];
    int foundIdx = -1;
    for (int i = 0; i < m_actionCombo->count(); ++i) {
        const QString data = m_actionCombo->itemData(i).toString();
        if (data != QStringLiteral("__custom__")
            && !data.compare(action.name, Qt::CaseInsensitive)) {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx >= 0) {
        m_actionCombo->setCurrentIndex(foundIdx);
    } else {
        const int customIdx = m_actionCombo->findData(QStringLiteral("__custom__"));
        if (customIdx >= 0) {
            m_actionCombo->setCurrentIndex(customIdx);
        }
        m_customActionName->setText(action.name);
    }
    onActionChanged();

    switch (pageIndexForAction(action.name)) {
    case PageExecute:
        m_execCommand->setText(action.paramValue(QStringLiteral("command")));
        break;
    case PageEdge: {
        const QString dir = action.paramValue(QStringLiteral("direction"));
        if (!dir.isEmpty()) {
            m_edgeDirection->setCurrentText(dir);
        }
        const QString combine = action.paramValue(QStringLiteral("combine"));
        m_edgeCombine->setChecked(!combine.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
                                  || !combine.compare(QStringLiteral("true"), Qt::CaseInsensitive));
        break;
    }
    case PageRegion:
        m_regionEdit->setText(action.paramValue(QStringLiteral("region")));
        break;
    case PageDesktop: {
        const QString to = action.paramValue(QStringLiteral("to"));
        if (!to.isEmpty()) {
            m_desktopTo->setCurrentText(to);
        }
        const QString wrap = action.paramValue(QStringLiteral("wrap"));
        if (!wrap.isEmpty()) {
            m_desktopWrap->setChecked(!wrap.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
                                      || !wrap.compare(QStringLiteral("true"), Qt::CaseInsensitive));
        }
        const QString follow = action.paramValue(QStringLiteral("follow"));
        if (!follow.isEmpty()) {
            m_desktopFollow->setChecked(
                    !follow.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
                    || !follow.compare(QStringLiteral("true"), Qt::CaseInsensitive));
        }
        break;
    }
    case PageMenu: {
        const QString menu = action.paramValue(QStringLiteral("menu"));
        if (!menu.isEmpty()) {
            m_menuName->setCurrentText(menu);
        }
        const QString atCursor = action.paramValue(QStringLiteral("atCursor"));
        if (!atCursor.isEmpty()) {
            m_menuAtCursor->setChecked(
                    !atCursor.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
                    || !atCursor.compare(QStringLiteral("true"), Qt::CaseInsensitive));
        }
        break;
    }
    case PageCustom:
        m_customTable->setRowCount(0);
        for (const auto &param : action.params) {
            const int row = m_customTable->rowCount();
            m_customTable->insertRow(row);
            m_customTable->setItem(row, 0, new QTableWidgetItem(param.first));
            m_customTable->setItem(row, 1, new QTableWidgetItem(param.second));
        }
        break;
    default:
        break;
    }
}

void KeybindDialog::onActionChanged()
{
    const QString actionName = selectedActionName();
    const int page = pageIndexForAction(actionName);
    m_paramStack->setCurrentIndex(page);

    if (page == PageEdge) {
        m_edgeCombine->setVisible(
                !actionName.compare(QStringLiteral("SnapToEdge"), Qt::CaseInsensitive));
    } else if (page == PageDesktop) {
        const bool isGoTo = !actionName.compare(QStringLiteral("GoToDesktop"), Qt::CaseInsensitive);
        m_desktopWrap->setVisible(isGoTo);
        m_desktopFollow->setVisible(!isGoTo);
    }

    updateValidation();
}

void KeybindDialog::updateValidation()
{
    const QString key = m_recorder->key();
    const bool validKey = isValidLabwcKey(key);
    const bool duplicate = m_model && validKey && m_model->findDuplicateRow(key, m_editRow) >= 0;

    if (!key.isEmpty() && !validKey) {
        m_warningLabel->setText(tr("Invalid shortcut syntax (use e.g. W-Return, C-S-r, F12)."));
        m_warningLabel->show();
    } else if (duplicate) {
        m_warningLabel->setText(
                tr("Warning: '%1' is already assigned to another shortcut.").arg(key));
        m_warningLabel->show();
    } else {
        m_warningLabel->hide();
    }

    bool okEnabled = validKey;
    if (!m_baseEntry.isComplex) {
        const QString actionName = selectedActionName();
        if (actionName.isEmpty()) {
            okEnabled = false;
        } else if (!isCustomSelected()) {
            switch (pageIndexForAction(actionName)) {
            case PageExecute:
                if (m_execCommand->text().trimmed().isEmpty()) {
                    okEnabled = false;
                }
                break;
            case PageRegion:
                if (m_regionEdit->text().trimmed().isEmpty()) {
                    okEnabled = false;
                }
                break;
            case PageDesktop:
                if (m_desktopTo->currentText().trimmed().isEmpty()) {
                    okEnabled = false;
                }
                break;
            case PageMenu:
                if (m_menuName->currentText().trimmed().isEmpty()) {
                    okEnabled = false;
                }
                break;
            default:
                break;
            }
        }
    }

    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(okEnabled);
}

KeybindEntry KeybindDialog::result() const
{
    KeybindEntry out = m_baseEntry;
    out.key = m_recorder->key();

    if (m_onReleaseCheck->isChecked()) {
        out.setExtraAttr(QStringLiteral("onRelease"), QStringLiteral("yes"));
    } else {
        out.removeExtraAttr(QStringLiteral("onRelease"));
    }

    if (out.isComplex) {
        return out;
    }

    out.actions.clear();
    KeybindAction action;
    action.name = selectedActionName();

    switch (pageIndexForAction(action.name)) {
    case PageExecute:
        action.setParam(QStringLiteral("command"), m_execCommand->text().trimmed());
        break;
    case PageEdge:
        action.setParam(QStringLiteral("direction"), m_edgeDirection->currentText());
        if (!action.name.compare(QStringLiteral("SnapToEdge"), Qt::CaseInsensitive)) {
            action.setParam(QStringLiteral("combine"),
                            m_edgeCombine->isChecked() ? QStringLiteral("yes")
                                                       : QStringLiteral("no"));
        }
        break;
    case PageRegion:
        action.setParam(QStringLiteral("region"), m_regionEdit->text().trimmed());
        break;
    case PageDesktop:
        action.setParam(QStringLiteral("to"), m_desktopTo->currentText().trimmed());
        if (!action.name.compare(QStringLiteral("GoToDesktop"), Qt::CaseInsensitive)) {
            action.setParam(QStringLiteral("wrap"),
                            m_desktopWrap->isChecked() ? QStringLiteral("yes")
                                                       : QStringLiteral("no"));
        } else {
            action.setParam(QStringLiteral("follow"),
                            m_desktopFollow->isChecked() ? QStringLiteral("yes")
                                                         : QStringLiteral("no"));
        }
        break;
    case PageMenu:
        action.setParam(QStringLiteral("menu"), m_menuName->currentText().trimmed());
        action.setParam(QStringLiteral("atCursor"),
                        m_menuAtCursor->isChecked() ? QStringLiteral("yes")
                                                    : QStringLiteral("no"));
        break;
    case PageCustom:
        for (int row = 0; row < m_customTable->rowCount(); ++row) {
            const QTableWidgetItem *kItem = m_customTable->item(row, 0);
            const QTableWidgetItem *vItem = m_customTable->item(row, 1);
            const QString k = kItem ? kItem->text().trimmed() : QString();
            const QString v = vItem ? vItem->text() : QString();
            if (!k.isEmpty()) {
                action.params.append({ k, v });
            }
        }
        break;
    default:
        break;
    }

    out.actions.append(action);
    return out;
}
