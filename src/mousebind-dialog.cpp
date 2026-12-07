// SPDX-License-Identifier: GPL-2.0-only
#include "mousebind-dialog.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

MousebindDialog::MousebindDialog(const MousebindEntry *initialEntry, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(initialEntry ? tr("Edit Mousebind") : tr("Add Mousebind"));
    setMinimumWidth(440);

    if (initialEntry) {
        m_baseEntry = *initialEntry;
    }

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QFormLayout *form = new QFormLayout();

    m_contextCombo = new QComboBox(this);
    m_contextCombo->setEditable(true);
    m_contextCombo->addItems(mousebindContexts());
    if (!m_baseEntry.context.isEmpty()) {
        m_contextCombo->setCurrentText(m_baseEntry.context);
    }

    m_eventCombo = new QComboBox(this);
    m_eventCombo->addItems({ QStringLiteral("Press"), QStringLiteral("Release"),
                             QStringLiteral("Click"), QStringLiteral("DoubleClick"),
                             QStringLiteral("Drag"), QStringLiteral("Scroll") });
    if (!m_baseEntry.actionType.isEmpty()) {
        m_eventCombo->setCurrentText(m_baseEntry.actionType);
    }

    m_triggerCombo = new QComboBox(this);
    m_triggerCombo->setEditable(true);
    updateTriggerSuggestions();
    if (!m_baseEntry.triggerValue.isEmpty()) {
        m_triggerCombo->setCurrentText(m_baseEntry.triggerValue);
    }

    m_complexLabel = new QLabel(
            tr("This mousebind uses multiple or nested actions; its actions will be preserved "
               "intact."),
            this);
    m_complexLabel->setWordWrap(true);
    m_complexLabel->setVisible(m_baseEntry.isComplex);

    m_actionCombo = new QComboBox(this);
    m_actionCombo->setEditable(true);
    m_actionCombo->addItems({
            QStringLiteral("Focus"),
            QStringLiteral("Raise"),
            QStringLiteral("Lower"),
            QStringLiteral("Move"),
            QStringLiteral("Resize"),
            QStringLiteral("Close"),
            QStringLiteral("Iconify"),
            QStringLiteral("ToggleMaximize"),
            QStringLiteral("ToggleFullscreen"),
            QStringLiteral("ToggleShade"),
            QStringLiteral("ToggleOmnipresent"),
            QStringLiteral("ShowMenu"),
            QStringLiteral("GoToDesktop"),
            QStringLiteral("Execute"),
    });

    m_paramsEdit = new QLineEdit(this);
    m_paramsEdit->setPlaceholderText(
            tr("Optional key=value pairs (e.g. menu=client-menu, command=foot)"));

    if (m_baseEntry.isComplex) {
        m_actionCombo->setCurrentText(formatMousebindActionName(m_baseEntry));
        m_actionCombo->setEnabled(false);
        m_paramsEdit->setEnabled(false);
    } else if (!m_baseEntry.actions.isEmpty()) {
        const KeybindAction &act = m_baseEntry.actions[0];
        m_actionCombo->setCurrentText(act.name);
        QStringList pairs;
        for (const auto &p : act.params) {
            pairs.append(QStringLiteral("%1=%2").arg(p.first, p.second));
        }
        m_paramsEdit->setText(pairs.join(QStringLiteral(" ")));
    }

    form->addRow(tr("Context:"), m_contextCombo);
    form->addRow(tr("Event:"), m_eventCombo);
    form->addRow(tr("Button / Direction:"), m_triggerCombo);
    form->addRow(QString(), m_complexLabel);
    form->addRow(tr("Action:"), m_actionCombo);
    form->addRow(tr("Parameters:"), m_paramsEdit);
    mainLayout->addLayout(form);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    mainLayout->addWidget(m_buttons);

    connect(m_eventCombo, &QComboBox::currentTextChanged, this, [this](const QString &) {
        updateTriggerSuggestions();
        updateValidation();
    });
    connect(m_contextCombo, &QComboBox::currentTextChanged, this,
            [this](const QString &) { updateValidation(); });
    connect(m_triggerCombo, &QComboBox::currentTextChanged, this,
            [this](const QString &) { updateValidation(); });
    connect(m_actionCombo, &QComboBox::currentTextChanged, this,
            [this](const QString &) { updateValidation(); });
    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    updateValidation();
}

MousebindDialog::~MousebindDialog() = default;

void MousebindDialog::updateTriggerSuggestions()
{
    const QString prev = m_triggerCombo->currentText();
    m_triggerCombo->clear();
    if (!m_eventCombo->currentText().compare(QStringLiteral("Scroll"), Qt::CaseInsensitive)) {
        m_triggerCombo->addItems({ QStringLiteral("Up"), QStringLiteral("Down"),
                                   QStringLiteral("Left"), QStringLiteral("Right") });
    } else {
        m_triggerCombo->addItems({ QStringLiteral("Left"), QStringLiteral("Right"),
                                   QStringLiteral("Middle"), QStringLiteral("Side"),
                                   QStringLiteral("Extra"), QStringLiteral("W-Left"),
                                   QStringLiteral("W-Right") });
    }
    if (!prev.isEmpty()) {
        m_triggerCombo->setCurrentText(prev);
    }
}

void MousebindDialog::updateValidation()
{
    const bool valid = !m_contextCombo->currentText().trimmed().isEmpty()
            && !m_triggerCombo->currentText().trimmed().isEmpty()
            && (m_baseEntry.isComplex || !m_actionCombo->currentText().trimmed().isEmpty());
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(valid);
}

MousebindEntry MousebindDialog::result() const
{
    MousebindEntry out = m_baseEntry;
    out.context = m_contextCombo->currentText().trimmed();
    out.actionType = m_eventCombo->currentText().trimmed();
    out.triggerAttr =
            !out.actionType.compare(QStringLiteral("Scroll"), Qt::CaseInsensitive)
                    ? QStringLiteral("direction")
                    : QStringLiteral("button");
    out.triggerValue = m_triggerCombo->currentText().trimmed();

    if (out.isComplex) {
        return out;
    }

    out.actions.clear();
    KeybindAction act;
    act.name = m_actionCombo->currentText().trimmed();

    const QString rawParams = m_paramsEdit->text().trimmed();
    if (!rawParams.isEmpty()) {
        // Parse key=value tokens while respecting quoted values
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
                act.params.append({ k, v });
            }
        }
    }

    out.actions.append(act);
    return out;
}
