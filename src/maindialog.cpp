#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>
#include <QPushButton>
#include <QStyle>
#include "appearance.h"
#include "behaviour.h"
#include "mouse.h"
#include "mousebinds.h"
#include "keyboard.h"
#include "shortcuts.h"
#include "desktops.h"
#include "windowswitcher.h"
#include "regions.h"
#include "windowrules.h"
#include "touchscreen.h"
#include "tablet.h"
#include "about.h"
#include "template.h"

#include <QDir>
#include <QFile>
#include <QString>
#include <QStandardPaths>
#include <QTextStream>
#include <string>
#include <unistd.h>
#include "environment.h"
#include "find-themes.h"
#include "log.h"
#include "macros.h"
#include "maindialog.h"
#include "xml.h"

MainDialog::MainDialog(QWidget *parent) : QDialog(parent)
{
    QVBoxLayout *verticalLayout = new QVBoxLayout(this);
    verticalLayout->setContentsMargins(6, 6, 6, 6);

    QWidget *widget = new QWidget(this);

    QHBoxLayout *horizontalLayout = new QHBoxLayout(widget);
    horizontalLayout->setContentsMargins(6, 6, 6, 6);

    // List Widget on the Left
    QListWidget *list = new QListWidget(widget);

    QListWidgetItem *item0 = new QListWidgetItem(list);
    item0->setIcon(QIcon::fromTheme("applications-graphics"));
    item0->setText(tr("Appearance"));

    QListWidgetItem *item1 = new QListWidgetItem(list);
    item1->setIcon(QIcon::fromTheme("preferences-desktop"));
    item1->setText(tr("Behaviour"));

    QListWidgetItem *item2 = new QListWidgetItem(list);
    item2->setIcon(QIcon::fromTheme("input-mouse"));
    item2->setText(tr("Mouse & Touchpad"));

    QListWidgetItem *itemMousebinds = new QListWidgetItem(list);
    itemMousebinds->setIcon(QIcon::fromTheme("input-mouse"));
    itemMousebinds->setText(tr("Mousebinds"));

    QListWidgetItem *item3 = new QListWidgetItem(list);
    item3->setIcon(QIcon::fromTheme("preferences-desktop-keyboard"));
    item3->setText(tr("Keyboard"));

    QListWidgetItem *itemShortcuts = new QListWidgetItem(list);
    itemShortcuts->setIcon(QIcon::fromTheme("preferences-desktop-keyboard-shortcuts",
                                            QIcon::fromTheme("input-keyboard")));
    itemShortcuts->setText(tr("Shortcuts"));

    QListWidgetItem *itemDesktops = new QListWidgetItem(list);
    itemDesktops->setIcon(QIcon::fromTheme("preferences-desktop-virtualdesktops",
                                           QIcon::fromTheme("preferences-desktop")));
    itemDesktops->setText(tr("Workspaces"));

    QListWidgetItem *itemSwitcher = new QListWidgetItem(list);
    itemSwitcher->setIcon(QIcon::fromTheme("preferences-system-windows",
                                           QIcon::fromTheme("preferences-desktop")));
    itemSwitcher->setText(tr("Window Switcher"));

    QListWidgetItem *itemRegions = new QListWidgetItem(list);
    itemRegions->setIcon(QIcon::fromTheme("view-grid", QIcon::fromTheme("preferences-desktop")));
    itemRegions->setText(tr("Regions & Margins"));

    QListWidgetItem *itemRules = new QListWidgetItem(list);
    itemRules->setIcon(QIcon::fromTheme("preferences-system-windows-actions",
                                        QIcon::fromTheme("preferences-desktop")));
    itemRules->setText(tr("Window Rules"));

    QListWidgetItem *item4 = new QListWidgetItem(list);
    item4->setIcon(QIcon::fromTheme("preferences-desktop-touchscreen"));
    item4->setText(tr("Touchscreen"));

    QListWidgetItem *itemTablet = new QListWidgetItem(list);
    itemTablet->setIcon(QIcon::fromTheme("input-tablet",
                                         QIcon::fromTheme("preferences-desktop-touchscreen")));
    itemTablet->setText(tr("Tablet"));

    QListWidgetItem *item5 = new QListWidgetItem(list);
    item5->setIcon(QIcon::fromTheme("help-about"));
    item5->setText(tr("About"));

    if (!qgetenv("LABWC_TWEAKS_SHOW_TEMPLATE").isEmpty()) {
        QListWidgetItem *item99 = new QListWidgetItem(list);
        item99->setIcon(QIcon::fromTheme("preferences-system"));
        item99->setText("Template");
    }

    QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    sizePolicy.setHorizontalStretch(0);
    sizePolicy.setVerticalStretch(0);
    sizePolicy.setHeightForWidth(list->sizePolicy().hasHeightForWidth());
    list->setSizePolicy(sizePolicy);
    list->setSizeAdjustPolicy(QAbstractScrollArea::SizeAdjustPolicy::AdjustToContents);
    list->setCurrentRow(0);
    list->setFixedWidth(list->sizeHintForColumn(0) + 2 * list->frameWidth()
                        + list->style()->pixelMetric(QStyle::PM_ScrollBarExtent) + 12);

    horizontalLayout->addWidget(list);

    // The stack containing all the pages
    QStackedWidget *stack = new QStackedWidget(widget);

    m_pageAppearance = new Appearance();
    stack->addWidget(m_pageAppearance);

    m_pageBehaviour = new Behaviour();
    stack->addWidget(m_pageBehaviour);

    m_pageMouse = new Mouse();
    stack->addWidget(m_pageMouse);

    m_pageMousebinds = new Mousebinds();
    stack->addWidget(m_pageMousebinds);

    m_pageKeyboard = new Keyboard();
    stack->addWidget(m_pageKeyboard);

    m_pageShortcuts = new Shortcuts();
    stack->addWidget(m_pageShortcuts);

    m_pageDesktops = new Desktops();
    stack->addWidget(m_pageDesktops);

    m_pageWindowSwitcher = new WindowSwitcher();
    stack->addWidget(m_pageWindowSwitcher);

    m_pageRegions = new Regions();
    stack->addWidget(m_pageRegions);

    m_pageWindowRules = new WindowRules();
    stack->addWidget(m_pageWindowRules);

    m_pageTouchscreen = new Touchscreen();
    stack->addWidget(m_pageTouchscreen);

    m_pageTablet = new Tablet();
    stack->addWidget(m_pageTablet);

    m_pageAbout = new About();
    stack->addWidget(m_pageAbout);

    if (!qgetenv("LABWC_TWEAKS_SHOW_TEMPLATE").isEmpty()) {
        m_pageTemplate = new Template();
        stack->addWidget(m_pageTemplate);
    }

    horizontalLayout->addWidget(stack);

    verticalLayout->addWidget(widget);

    m_buttonBox = new QDialogButtonBox(this);
    m_buttonBox->setOrientation(Qt::Orientation::Horizontal);
    m_buttonBox->setStandardButtons(QDialogButtonBox::StandardButton::Apply
                                    | QDialogButtonBox::StandardButton::Close);
    m_buttonBox->setCenterButtons(false);

    verticalLayout->addWidget(m_buttonBox);

    // Change pages when list items are clicked
    QObject::connect(list, SIGNAL(currentRowChanged(int)), stack, SLOT(setCurrentIndex(int)));

    // Close Button
    QObject::connect(m_buttonBox, SIGNAL(rejected()), this, SLOT(reject()));

    // Apply Button
    QObject::connect(m_buttonBox, &QDialogButtonBox::clicked, [&](QAbstractButton *button) {
        if (m_buttonBox->standardButton(button) == QDialogButtonBox::Apply) {
            onApply();
        }
    });

    connect(m_pageMouse, &Mouse::validityChanged, this, [this](bool valid) {
        m_buttonBox->button(QDialogButtonBox::Apply)->setEnabled(valid);
    });
    activate();
}

MainDialog::~MainDialog()
{
    xml_finish();
}

// Init settings and setup UI widgets
void MainDialog::activate()
{
    m_pageAppearance->activate();
    m_pageBehaviour->activate();
    m_pageMouse->activate();
    m_pageMousebinds->activate();
    m_pageKeyboard->activate();
    m_pageShortcuts->activate();
    m_pageDesktops->activate();
    m_pageWindowSwitcher->activate();
    m_pageRegions->activate();
    m_pageWindowRules->activate();
    m_pageTouchscreen->activate();
    m_pageTablet->activate();
    m_pageAbout->loadInfo();
    m_pageAbout->getEnv();
    if (!qgetenv("LABWC_TWEAKS_SHOW_TEMPLATE").isEmpty()) {
        m_pageTemplate->activate();
    }
}

void MainDialog::onApply()
{
    if (!m_pageMouse->isValid()) {
        return;
    }
    m_pageAppearance->onApply();
    m_pageBehaviour->onApply();
    m_pageMouse->onApply();
    m_pageMousebinds->onApply();
    m_pageKeyboard->onApply();
    m_pageShortcuts->onApply();
    m_pageDesktops->onApply();
    m_pageWindowSwitcher->onApply();
    m_pageRegions->onApply();
    m_pageWindowRules->onApply();
    m_pageTouchscreen->onApply();
    m_pageTablet->onApply();

    xml_save();
    environmentSave();

    /* reconfigure labwc */
    if (!fork()) {
        execl("/bin/sh", "/bin/sh", "-c", "labwc -r", (void *)NULL);
    }
}
