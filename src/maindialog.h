#ifndef MAINDIALOG_H
#define MAINDIALOG_H
#include <QDialog>
#include <QDialogButtonBox>
#include "settings.h"

class Appearance;
class Behaviour;
class Mouse;
class Mousebinds;
class Keyboard;
class Shortcuts;
class Desktops;
class WindowSwitcher;
class Regions;
class WindowRules;
class Touchscreen;
class Tablet;
class About;
class Template;

class MainDialog : public QDialog
{
    Q_OBJECT

public:
    MainDialog(QWidget *parent = nullptr);
    ~MainDialog();
    void activate();

private:
    void onApply();

    QDialogButtonBox *m_buttonBox;
    Appearance *m_pageAppearance;
    Behaviour *m_pageBehaviour;
    Mouse *m_pageMouse;
    Mousebinds *m_pageMousebinds;
    Keyboard *m_pageKeyboard;
    Shortcuts *m_pageShortcuts;
    Desktops *m_pageDesktops;
    WindowSwitcher *m_pageWindowSwitcher;
    Regions *m_pageRegions;
    WindowRules *m_pageWindowRules;
    Touchscreen *m_pageTouchscreen;
    Tablet *m_pageTablet;
    About *m_pageAbout;
    Template *m_pageTemplate;
};
#endif // MAINDIALOG_H
