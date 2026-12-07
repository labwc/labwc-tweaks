#ifndef APPEARANCE_H
#define APPEARANCE_H
#include <QVector>
#include <QWidget>
#include "theme-config.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class pageAppearance;
}
QT_END_NAMESPACE

class Appearance : public QWidget
{
    Q_OBJECT

public:
    Appearance(QWidget *parent = nullptr);
    ~Appearance();

    void activate();
    void onApply();

private:
    void updateFontDisplay();
    void chooseCurrentFont();
    void resetCurrentFont();

    Ui::pageAppearance *ui;
    QVector<ThemeFontConfig> m_fonts;
};
#endif // APPEARANCE_H
