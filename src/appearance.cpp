#include "appearance.h"
#include <QFontDialog>
#include "find-themes.h"
#include "macros.h"
#include "settings.h"
#include "pair.h"
#include "./ui_appearance.h"

Appearance::Appearance(QWidget *parent) : QWidget(parent), ui(new Ui::pageAppearance)
{
    ui->setupUi(this);
    connect(ui->fontPlace, &QComboBox::currentIndexChanged, this,
            [this](int) { updateFontDisplay(); });
    connect(ui->fontSelectButton, &QPushButton::clicked, this, &Appearance::chooseCurrentFont);
    connect(ui->fontResetButton, &QPushButton::clicked, this, &Appearance::resetCurrentFont);
}

Appearance::~Appearance()
{
    delete ui;
}

void Appearance::activate()
{
    /* Labwc Theme */
    settingsAddXmlStr("/labwc_config/theme/name", "");
    QStringList labwcThemes = findLabwcThemes();
    ui->openboxTheme->addItems(labwcThemes);
    ui->openboxTheme->setCurrentIndex(labwcThemes.indexOf(getStr("/labwc_config/theme/name")));

    /* Corner Radius */
    settingsAddXmlInt("/labwc_config/theme/cornerRadius", 8);
    ui->cornerRadius->setValue(getInt("/labwc_config/theme/cornerRadius"));
    ui->cornerRadius->setToolTip(tr("Radius of server side decoration top corners"));

    /* Drop Shadows */
    settingsAddXmlBoo("/labwc_config/theme/dropShadows", false);
    ui->dropShadows->setChecked(getBool("/labwc_config/theme/dropShadows"));
    ui->dropShadows->setToolTip(tr("Render drop-shadows behind windows"));

    /* Drop Shadows On Tiled */
    settingsAddXmlBoo("/labwc_config/theme/dropShadowsOnTiled", false);
    ui->dropShadowsOnTiled->setChecked(getBool("/labwc_config/theme/dropShadowsOnTiled"));
    ui->dropShadowsOnTiled->setToolTip(tr("Render drop-shadows behind tiled windows"));

    // Disable it when Drop Shadows is unchecked
    ui->dropShadowsOnTiled->setEnabled(ui->dropShadows->isChecked());
    connect(ui->dropShadows, &QCheckBox::toggled, ui->dropShadowsOnTiled, &QWidget::setEnabled);

    /* Icon Theme */
    settingsAddXmlStr("/labwc_config/theme/icon", "");
    QStringList themes = findIconThemes(LAB_ICON_THEME_TYPE_ICON);
    ui->iconTheme->addItems(themes);
    ui->iconTheme->setCurrentIndex(themes.indexOf(getStr("/labwc_config/theme/icon")));

    /* Fallback App Icon */
    settingsAddXmlStr("/labwc_config/theme/fallbackAppIcon", "");
    ui->fallbackAppIcon->setText(getStr("/labwc_config/theme/fallbackAppIcon"));
    ui->fallbackAppIcon->setPlaceholderText(QStringLiteral("labwc"));
    ui->fallbackAppIcon->setToolTip(
            tr("Fallback icon name used when a window provides no icon"));

    /* Decoration */
    settingsAddXmlStr("/labwc_config/core/decoration", "server");
    ui->decoration->setToolTip(tr("Specify decorations for xdg-shell windows"));

    QVector<QSharedPointer<Pair>> decorations;
    decorations.append(
            QSharedPointer<Pair>(new Pair("server", tr("Server Side Decoration (SSD)"))));
    decorations.append(
            QSharedPointer<Pair>(new Pair("client", tr("Client Side Decoration (CSD)"))));

    QString current_decoration = getStr("/labwc_config/core/decoration");
    int decoration_index = -1;
    foreach (auto decoration, decorations) {
        ui->decoration->addItem(decoration.get()->description(),
                                QVariant(decoration.get()->value()));
        ++decoration_index;
        if (current_decoration == decoration.get()->value()) {
            ui->decoration->setCurrentIndex(decoration_index);
        }
    }

    /* Maximized Decoration */
    settingsAddXmlStr("/labwc_config/theme/maximizedDecoration", "titlebar");
    ui->maximizedDecoration->setToolTip(tr("Show server side decorations on maximized windows"));

    QVector<QSharedPointer<Pair>> maximized_decorations;
    maximized_decorations.append(QSharedPointer<Pair>(new Pair("titlebar", tr("Titlebar"))));
    maximized_decorations.append(QSharedPointer<Pair>(new Pair("none", tr("None"))));

    QString current_maximized_decoration = getStr("/labwc_config/theme/maximizedDecoration");
    int maximized_decoration_index = -1;
    foreach (auto maximized_decoration, maximized_decorations) {
        ui->maximizedDecoration->addItem(maximized_decoration.get()->description(),
                                         QVariant(maximized_decoration.get()->value()));
        ++maximized_decoration_index;
        if (current_maximized_decoration == maximized_decoration.get()->value()) {
            ui->maximizedDecoration->setCurrentIndex(maximized_decoration_index);
        }
    }

    /* Titlebar Layout */
    settingsAddXmlStr("/labwc_config/theme/titlebar/layout", "icon:iconify,max,close");
    ui->titlebarLayout->addItems({
            QStringLiteral("icon:iconify,max,close"),
            QStringLiteral("close,max,iconify:icon"),
            QStringLiteral("menu:iconify,max,close"),
            QStringLiteral(":iconify,max,close"),
    });
    ui->titlebarLayout->setCurrentText(getStr("/labwc_config/theme/titlebar/layout"));
    ui->titlebarLayout->setToolTip(
            tr("Order of titlebar elements separated by ':' into left and right"));

    /* Show Title */
    settingsAddXmlBoo("/labwc_config/theme/titlebar/showTitle", true);
    ui->showTitle->setChecked(getBool("/labwc_config/theme/titlebar/showTitle"));

    /* Keep Border */
    settingsAddXmlBoo("/labwc_config/theme/keepBorder", true);
    ui->keepBorder->setChecked(getBool("/labwc_config/theme/keepBorder"));

    /* Fonts */
    m_fonts = loadThemeFonts();
    ui->fontPlace->clear();
    ui->fontPlace->addItem(tr("Active Window"), QStringLiteral("ActiveWindow"));
    ui->fontPlace->addItem(tr("Inactive Window"), QStringLiteral("InActiveWindow"));
    ui->fontPlace->addItem(tr("Menu Header"), QStringLiteral("MenuHeader"));
    ui->fontPlace->addItem(tr("Menu Item"), QStringLiteral("MenuItem"));
    ui->fontPlace->addItem(tr("On-Screen Display"), QStringLiteral("OnScreenDisplay"));
    updateFontDisplay();
}

void Appearance::updateFontDisplay()
{
    const int idx = ui->fontPlace->currentIndex();
    if (idx < 0 || idx >= m_fonts.size()) {
        return;
    }
    const ThemeFontConfig &cfg = m_fonts.at(idx);
    if (!cfg.defined) {
        ui->fontDisplayLabel->setText(tr("Theme default"));
        ui->fontDisplayLabel->setFont(font());
        ui->fontResetButton->setEnabled(false);
    } else {
        QString desc = QStringLiteral("%1 %2").arg(cfg.name).arg(cfg.size);
        if (cfg.weight.compare(QStringLiteral("normal"), Qt::CaseInsensitive)) {
            desc += QStringLiteral(" %1").arg(cfg.weight);
        }
        if (cfg.slant.compare(QStringLiteral("normal"), Qt::CaseInsensitive)) {
            desc += QStringLiteral(" %1").arg(cfg.slant);
        }
        ui->fontDisplayLabel->setText(desc);
        QFont preview(cfg.name, cfg.size);
        preview.setBold(!cfg.weight.compare(QStringLiteral("bold"), Qt::CaseInsensitive));
        preview.setItalic(!cfg.slant.compare(QStringLiteral("italic"), Qt::CaseInsensitive));
        ui->fontDisplayLabel->setFont(preview);
        ui->fontResetButton->setEnabled(true);
    }
}

void Appearance::chooseCurrentFont()
{
    const int idx = ui->fontPlace->currentIndex();
    if (idx < 0 || idx >= m_fonts.size()) {
        return;
    }
    ThemeFontConfig &cfg = m_fonts[idx];
    QFont initial(cfg.name, cfg.size);
    initial.setBold(!cfg.weight.compare(QStringLiteral("bold"), Qt::CaseInsensitive));
    if (!cfg.slant.compare(QStringLiteral("italic"), Qt::CaseInsensitive)) {
        initial.setStyle(QFont::StyleItalic);
    } else if (!cfg.slant.compare(QStringLiteral("oblique"), Qt::CaseInsensitive)) {
        initial.setStyle(QFont::StyleOblique);
    } else {
        initial.setStyle(QFont::StyleNormal);
    }

    bool ok = false;
    const QFont chosen = QFontDialog::getFont(&ok, initial, this, tr("Select Font"));
    if (!ok) {
        return;
    }

    cfg.name = chosen.family();
    cfg.size = chosen.pointSize() > 0 ? chosen.pointSize() : 10;
    cfg.weight = chosen.bold() ? QStringLiteral("bold") : QStringLiteral("normal");
    switch (chosen.style()) {
    case QFont::StyleItalic:
        cfg.slant = QStringLiteral("italic");
        break;
    case QFont::StyleOblique:
        cfg.slant = QStringLiteral("oblique");
        break;
    default:
        cfg.slant = QStringLiteral("normal");
        break;
    }
    cfg.defined = true;
    cfg.dirty = true;
    updateFontDisplay();
}

void Appearance::resetCurrentFont()
{
    const int idx = ui->fontPlace->currentIndex();
    if (idx < 0 || idx >= m_fonts.size()) {
        return;
    }
    ThemeFontConfig &cfg = m_fonts[idx];
    if (!cfg.defined) {
        return;
    }
    cfg.defined = false;
    cfg.dirty = true;
    updateFontDisplay();
}

void Appearance::onApply()
{
    setInt("/labwc_config/theme/cornerRadius", ui->cornerRadius->value());
    setStr("/labwc_config/theme/name", TEXT(ui->openboxTheme));
    setBool("/labwc_config/theme/dropShadows", ui->dropShadows->isChecked());
    setBool("/labwc_config/theme/dropShadowsOnTiled", ui->dropShadowsOnTiled->isChecked());
    setStr("/labwc_config/theme/icon", TEXT(ui->iconTheme));
    setStr("/labwc_config/theme/fallbackAppIcon", ui->fallbackAppIcon->text().trimmed());
    setStr("/labwc_config/core/decoration", DATA(ui->decoration));
    setStr("/labwc_config/theme/maximizedDecoration", DATA(ui->maximizedDecoration));
    setStr("/labwc_config/theme/titlebar/layout", ui->titlebarLayout->currentText().trimmed());
    setBool("/labwc_config/theme/titlebar/showTitle", ui->showTitle->isChecked());
    setBool("/labwc_config/theme/keepBorder", ui->keepBorder->isChecked());
    saveThemeFonts(m_fonts);
}
