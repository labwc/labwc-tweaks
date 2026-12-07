/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once

#include <QWidget>

class QLineEdit;
class QPushButton;

class KeybindRecorder : public QWidget
{
    Q_OBJECT

public:
    explicit KeybindRecorder(QWidget *parent = nullptr);
    ~KeybindRecorder() override;

    QString key() const;
    void setKey(const QString &key);

signals:
    void keyChanged(const QString &key);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setRecording(bool recording);

    QLineEdit *m_edit;
    QPushButton *m_recordBtn;
    bool m_recording = false;
};
