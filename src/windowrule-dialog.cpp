// SPDX-License-Identifier: GPL-2.0-only
#include "windowrule-dialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

static QString formatParams(const KeybindAction &action)
{
    QStringList parts;
    for (const auto &p : action.params) {
        parts.append(QStringLiteral("%1=%2").arg(p.first, p.second));
    }
    return parts.join(QStringLiteral(" "));
}

WindowRuleDialog::WindowRuleDialog(const WindowRuleEntry *initialRule, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(initialRule ? tr("Edit Window Rule") : tr("Add Window Rule"));
    setMinimumWidth(500);

    if (initialRule) {
        m_baseRule = *initialRule;
    }

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    // Criteria
    QGroupBox *criteriaBox = new QGroupBox(tr("Match Criteria"), this);
    QFormLayout *criteriaForm = new QFormLayout(criteriaBox);
    m_identifier = new QLineEdit(m_baseRule.identifier, criteriaBox);
    m_identifier->setPlaceholderText(tr("app_id / WM_CLASS (wildcards * and ? allowed)"));
    m_title = new QLineEdit(m_baseRule.title, criteriaBox);
    m_type = new QComboBox(criteriaBox);
    m_type->setEditable(true);
    m_type->addItems({ QString(), QStringLiteral("xdg-shell"), QStringLiteral("xwayland") });
    m_type->setCurrentText(m_baseRule.type);
    m_sandboxEngine = new QLineEdit(m_baseRule.sandboxEngine, criteriaBox);
    m_sandboxAppId = new QLineEdit(m_baseRule.sandboxAppId, criteriaBox);
    m_matchOnce = new QCheckBox(tr("Match only the first matching window (matchOnce)"),
                                criteriaBox);
    m_matchOnce->setChecked(m_baseRule.matchOnce);

    criteriaForm->addRow(tr("Identifier:"), m_identifier);
    criteriaForm->addRow(tr("Title:"), m_title);
    criteriaForm->addRow(tr("Type:"), m_type);
    criteriaForm->addRow(tr("Sandbox engine:"), m_sandboxEngine);
    criteriaForm->addRow(tr("Sandbox app ID:"), m_sandboxAppId);
    criteriaForm->addRow(QString(), m_matchOnce);
    mainLayout->addWidget(criteriaBox);

    // Properties
    QGroupBox *propsBox = new QGroupBox(tr("Window Properties"), this);
    QFormLayout *propsForm = new QFormLayout(propsBox);
    for (const QString &propName : windowRulePropertyNames()) {
        QComboBox *combo = new QComboBox(propsBox);
        combo->addItem(tr("Default"), QString());
        combo->addItem(tr("Yes"), QStringLiteral("yes"));
        combo->addItem(tr("No"), QStringLiteral("no"));
        const QString current = m_baseRule.propertyValue(propName);
        if (!current.compare(QStringLiteral("yes"), Qt::CaseInsensitive)
            || !current.compare(QStringLiteral("true"), Qt::CaseInsensitive)) {
            combo->setCurrentIndex(1);
        } else if (!current.compare(QStringLiteral("no"), Qt::CaseInsensitive)
                   || !current.compare(QStringLiteral("false"), Qt::CaseInsensitive)) {
            combo->setCurrentIndex(2);
        }
        propsForm->addRow(propName + QLatin1Char(':'), combo);
        m_propCombos.append({ propName, combo });
    }
    mainLayout->addWidget(propsBox);

    // Actions
    QGroupBox *actionsBox = new QGroupBox(tr("Actions"), this);
    QVBoxLayout *actionsLayout = new QVBoxLayout(actionsBox);
    m_actionsTable = new QTableWidget(0, 2, actionsBox);
    m_actionsTable->setHorizontalHeaderLabels({ tr("Action"), tr("Parameters") });
    m_actionsTable->horizontalHeader()->setStretchLastSection(true);
    m_actionsTable->verticalHeader()->hide();
    m_actionsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_actionsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_actionsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    actionsLayout->addWidget(m_actionsTable);

    QHBoxLayout *actBtnRow = new QHBoxLayout();
    m_addActionBtn = new QPushButton(tr("Add Action"), actionsBox);
    m_removeActionBtn = new QPushButton(tr("Remove Action"), actionsBox);
    actBtnRow->addWidget(m_addActionBtn);
    actBtnRow->addWidget(m_removeActionBtn);
    actBtnRow->addStretch();
    actionsLayout->addLayout(actBtnRow);

    if (m_baseRule.isComplex) {
        actionsBox->setEnabled(false);
        QLabel *complexNote = new QLabel(
                tr("Nested actions in this rule will be preserved intact."), this);
        mainLayout->addWidget(complexNote);
    }
    mainLayout->addWidget(actionsBox);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(m_buttons);

    connect(m_addActionBtn, &QPushButton::clicked, this, &WindowRuleDialog::addAction);
    connect(m_removeActionBtn, &QPushButton::clicked, this, &WindowRuleDialog::removeAction);
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto validateSlot = [this] { updateValidation(); };
    connect(m_identifier, &QLineEdit::textChanged, this, validateSlot);
    connect(m_title, &QLineEdit::textChanged, this, validateSlot);
    connect(m_type, &QComboBox::currentTextChanged, this, validateSlot);
    connect(m_sandboxEngine, &QLineEdit::textChanged, this, validateSlot);
    connect(m_sandboxAppId, &QLineEdit::textChanged, this, validateSlot);

    populateActionsTable();
    updateValidation();
}

WindowRuleDialog::~WindowRuleDialog() = default;

void WindowRuleDialog::populateActionsTable()
{
    m_actionsTable->setRowCount(0);
    for (const KeybindAction &action : m_baseRule.actions) {
        const int row = m_actionsTable->rowCount();
        m_actionsTable->insertRow(row);
        m_actionsTable->setItem(row, 0, new QTableWidgetItem(action.name));
        m_actionsTable->setItem(row, 1, new QTableWidgetItem(formatParams(action)));
    }
}

void WindowRuleDialog::addAction()
{
    QDialog dlg(this);
    dlg.setWindowTitle(tr("Add Rule Action"));
    dlg.setMinimumWidth(360);

    QFormLayout *form = new QFormLayout(&dlg);
    QComboBox *nameCombo = new QComboBox(&dlg);
    nameCombo->setEditable(true);
    nameCombo->addItems({
            QStringLiteral("Maximize"),
            QStringLiteral("ToggleMaximize"),
            QStringLiteral("ToggleFullscreen"),
            QStringLiteral("ToggleDecorations"),
            QStringLiteral("ToggleAlwaysOnTop"),
            QStringLiteral("ToggleAlwaysOnBottom"),
            QStringLiteral("ToggleOmnipresent"),
            QStringLiteral("MoveTo"),
            QStringLiteral("ResizeTo"),
            QStringLiteral("AutoPlace"),
            QStringLiteral("SnapToEdge"),
            QStringLiteral("SnapToRegion"),
            QStringLiteral("SendToDesktop"),
            QStringLiteral("Focus"),
            QStringLiteral("Close"),
    });

    QLineEdit *paramsEdit = new QLineEdit(&dlg);
    paramsEdit->setPlaceholderText(tr("Optional key=value pairs (e.g. x=0 y=0)"));

    form->addRow(tr("Action:"), nameCombo);
    form->addRow(tr("Parameters:"), paramsEdit);

    QDialogButtonBox *btns =
            new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form->addRow(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted) {
        return;
    }

    const QString name = nameCombo->currentText().trimmed();
    if (name.isEmpty()) {
        return;
    }
    KeybindAction action;
    action.name = name;
    const QString rawParams = paramsEdit->text().trimmed();
    int i = 0;
    const int n = rawParams.size();
    while (i < n) {
        while (i < n && rawParams[i].isSpace()) {
            ++i;
        }
        if (i >= n) {
            break;
        }
        const int eq = rawParams.indexOf(QLatin1Char('='), i);
        if (eq <= i) {
            break;
        }
        const QString k = rawParams.mid(i, eq - i).trimmed();
        i = eq + 1;
        QString v;
        if (i < n && (rawParams[i] == QLatin1Char('"') || rawParams[i] == QLatin1Char('\''))) {
            const QChar quote = rawParams[i++];
            const int end = rawParams.indexOf(quote, i);
            if (end >= 0) {
                v = rawParams.mid(i, end - i);
                i = end + 1;
            } else {
                v = rawParams.mid(i);
                i = n;
            }
        } else {
            const int sp = rawParams.indexOf(QLatin1Char(' '), i);
            if (sp >= 0) {
                v = rawParams.mid(i, sp - i);
                i = sp + 1;
            } else {
                v = rawParams.mid(i);
                i = n;
            }
        }
        if (!k.isEmpty()) {
            action.params.append({ k, v });
        }
    }
    m_baseRule.actions.append(action);
    populateActionsTable();
}

void WindowRuleDialog::removeAction()
{
    const int row = m_actionsTable->currentRow();
    if (row < 0 || row >= m_baseRule.actions.size()) {
        return;
    }
    m_baseRule.actions.removeAt(row);
    populateActionsTable();
}

void WindowRuleDialog::updateValidation()
{
    const bool hasCriterion = !m_identifier->text().trimmed().isEmpty()
            || !m_title->text().trimmed().isEmpty()
            || !m_type->currentText().trimmed().isEmpty()
            || !m_sandboxEngine->text().trimmed().isEmpty()
            || !m_sandboxAppId->text().trimmed().isEmpty();
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(hasCriterion);
}

WindowRuleEntry WindowRuleDialog::result() const
{
    WindowRuleEntry out = m_baseRule;
    out.identifier = m_identifier->text().trimmed();
    out.title = m_title->text().trimmed();
    out.type = m_type->currentText().trimmed();
    out.sandboxEngine = m_sandboxEngine->text().trimmed();
    out.sandboxAppId = m_sandboxAppId->text().trimmed();
    out.matchOnce = m_matchOnce->isChecked();
    for (const auto &pair : m_propCombos) {
        out.setProperty(pair.first, pair.second->currentData().toString());
    }
    return out;
}
