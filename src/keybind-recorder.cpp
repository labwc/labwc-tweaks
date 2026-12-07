// SPDX-License-Identifier: GPL-2.0-only
#include "keybind-recorder.h"
#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPushButton>
#include "keybind.h"

KeybindRecorder::KeybindRecorder(QWidget *parent) : QWidget(parent)
{
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_edit = new QLineEdit(this);
    m_edit->setPlaceholderText(tr("e.g. W-Return, C-S-r"));
    layout->addWidget(m_edit, 1);

    m_recordBtn = new QPushButton(tr("Record"), this);
    m_recordBtn->setCheckable(true);
    m_recordBtn->setToolTip(
            tr("Click and press a key combination (compositor shortcuts can be typed manually)"));
    layout->addWidget(m_recordBtn);

    connect(m_edit, &QLineEdit::textChanged, this, &KeybindRecorder::keyChanged);
    connect(m_recordBtn, &QPushButton::toggled, this, &KeybindRecorder::setRecording);
}

KeybindRecorder::~KeybindRecorder()
{
    if (m_recording && qApp) {
        qApp->removeEventFilter(this);
    }
}

QString KeybindRecorder::key() const
{
    return m_edit->text().trimmed();
}

void KeybindRecorder::setKey(const QString &key)
{
    m_edit->setText(key);
}

void KeybindRecorder::setRecording(bool recording)
{
    if (m_recording == recording) {
        return;
    }
    m_recording = recording;

    if (m_recording) {
        m_recordBtn->setText(tr("Press keys..."));
        m_edit->setReadOnly(true);
        m_recordBtn->setFocus();
        if (qApp) {
            qApp->installEventFilter(this);
        }
    } else {
        if (qApp) {
            qApp->removeEventFilter(this);
        }
        m_edit->setReadOnly(false);
        m_recordBtn->setText(tr("Record"));
        if (m_recordBtn->isChecked()) {
            m_recordBtn->setChecked(false);
        }
    }
}

bool KeybindRecorder::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched);
    if (!m_recording) {
        return false;
    }

    if (event->type() == QEvent::ApplicationDeactivate) {
        setRecording(false);
        return false;
    }

    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }

    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Escape && keyEvent->modifiers() == Qt::NoModifier) {
            setRecording(false);
            return true;
        }

        const QString captured = qtKeyToLabwcKey(keyEvent->modifiers(), keyEvent->key(),
                                                 keyEvent->nativeVirtualKey());
        if (!captured.isEmpty()) {
            m_edit->setText(captured);
            setRecording(false);
        }
        return true;
    }

    return false;
}
