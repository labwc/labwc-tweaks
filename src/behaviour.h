#ifndef BEHAVIOUR_H
#define BEHAVIOUR_H
#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class pageBehaviour;
}
QT_END_NAMESPACE

class Behaviour : public QWidget
{
    Q_OBJECT

public:
    Behaviour(QWidget *parent = nullptr);
    ~Behaviour();

    void activate();
    void onApply();

private:
    Ui::pageBehaviour *ui;
    int m_origRangeInner = 10;
    int m_origRangeOuter = 10;
    int m_origDelayInner = 500;
    int m_origDelayOuter = 500;
    QString m_origPromptCommand;
};
#endif // BEHAVIOUR_H
