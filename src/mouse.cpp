#include "mouse.h"
#include <QInputDialog>
#include <QSignalBlocker>
#include "accel-curve-editor.h"
#include "environment.h"
#include "find-themes.h"
#include "macros.h"
#include "pair.h"
#include "settings.h"
#include "xml.h"
#include "./ui_mouse.h"

static void selectScrollButtonCombo(QComboBox *combo, int btn)
{
    if (btn <= 0) {
        combo->setCurrentIndex(0);
        return;
    }
    const int idx = combo->findData(btn);
    if (idx >= 0) {
        combo->setCurrentIndex(idx);
        return;
    }
    combo->addItem(QObject::tr("Button %1").arg(btn), btn);
    combo->setCurrentIndex(combo->count() - 1);
}

Mouse::Mouse(QWidget *parent) : QWidget(parent), ui(new Ui::pageMouse)
{
    ui->setupUi(this);
    m_curves = {
        new AccelCurveEditor("motionCurve", tr("Define Motion curve"), this),
        new AccelCurveEditor("scrollCurve", tr("Define Scroll curve"), this),
        new AccelCurveEditor("fallbackCurve", tr("Define Fallback curve"), this),
    };
    for (auto curve : m_curves) {
        ui->customCurvesLayout->addWidget(curve);
        connect(curve, &AccelCurveEditor::validityChanged, this, [this] {
            emit validityChanged(isValid());
        });
    }
    connect(ui->accelProfile, &QComboBox::currentIndexChanged, this, [this] {
        const bool custom = ui->accelProfile->currentData().toString() == "custom";
        ui->pointerSpeed->setEnabled(!custom);
        ui->label_pointerSpeed->setEnabled(!custom);
        ui->customCurves->setEnabled(custom && m_currentProfileIndex == 0);
        emit validityChanged(isValid());
    });
    connect(ui->deviceProfileCombo, &QComboBox::currentIndexChanged, this,
            &Mouse::onProfileChanged);
    connect(ui->scrollMethod, &QComboBox::currentIndexChanged, this, [this] {
        const bool onBtn = ui->scrollMethod->isEnabled()
                && !ui->scrollMethod->currentData().toString().compare(QStringLiteral("onbutton"),
                                                                       Qt::CaseInsensitive);
        ui->label_scrollButton->setEnabled(onBtn);
        ui->scrollButton->setEnabled(onBtn);
    });
    connect(ui->addProfileButton, &QPushButton::clicked, this, &Mouse::addDeviceProfile);
    connect(ui->removeProfileButton, &QPushButton::clicked, this, &Mouse::removeDeviceProfile);
}

Mouse::~Mouse()
{
    delete ui;
}

void Mouse::activate()
{
    /* Cursor Theme */
    settingsAddEnvStr("XCURSOR_THEME", "");
    QStringList cursorThemes = findIconThemes(LAB_ICON_THEME_TYPE_CURSOR);
    ui->cursorTheme->addItems(cursorThemes);
    ui->cursorTheme->setCurrentIndex(cursorThemes.indexOf(getStr("XCURSOR_THEME")));

    /* Cursor Size */
    settingsAddEnvInt("XCURSOR_SIZE", 24);
    ui->cursorSize->setValue(getInt("XCURSOR_SIZE"));

    /*~
     * For libinput settings we pick the default described the libinput documents, although
     * recognise that this is not 100% consistent across all devices. We think that this approach
     * makes for the least amount of user-surprises and it seems consistent with how some big
     * established compositors handle this.
     *
     * The exception is tap-to-click, which labwc enables by default for historic reasons.
     *
     * Ref:
     *   - https://wayland.freedesktop.org/libinput/doc/latest/configuration.html
     */

    /* Natural Scroll */
    settingsAddXmlBoo("/labwc_config/libinput/device/naturalScroll", false);
    ui->naturalScroll->setChecked(getBool("/labwc_config/libinput/device/naturalScroll"));

    /* Left Handed */
    settingsAddXmlBoo("/labwc_config/libinput/device/leftHanded", false);
    ui->leftHanded->setChecked(getBool("/labwc_config/libinput/device/leftHanded"));

    /* Pointer Speed */
    settingsAddXmlFlt("/labwc_config/libinput/device/pointerSpeed", 0.0f);
    ui->pointerSpeed->setValue(
            qRound(getFloat("/labwc_config/libinput/device/pointerSpeed") * 10.0f));

    /* Accel Profiles */
    settingsAddXmlStr("/labwc_config/libinput/device/accelProfile", "adaptive");
    QVector<QSharedPointer<Pair>> profiles;
    profiles.append(QSharedPointer<Pair>(new Pair("flat", tr("Flat"))));
    profiles.append(QSharedPointer<Pair>(new Pair("adaptive", tr("Adaptive"))));
    profiles.append(QSharedPointer<Pair>(new Pair("custom", tr("Custom"))));

    QString current_profile = getStr("/labwc_config/libinput/device/accelProfile");
    int profile_index = -1;
    foreach (auto profile, profiles) {
        ui->accelProfile->addItem(profile.get()->description(), QVariant(profile.get()->value()));
        ++profile_index;
        if (!current_profile.compare(profile.get()->value(), Qt::CaseInsensitive)) {
            ui->accelProfile->setCurrentIndex(profile_index);
        }
    }

    /* Tap to click */
    settingsAddXmlBoo("/labwc_config/libinput/device/tap", true);
    ui->tap->setChecked(getBool("/labwc_config/libinput/device/tap"));

    /* Tap Button Map */
    settingsAddXmlStr("/labwc_config/libinput/device/tapButtonMap", "lrm");
    QVector<QSharedPointer<Pair>> maps;
    maps.append(QSharedPointer<Pair>(new Pair("lrm", tr("left-right-middle"))));
    maps.append(QSharedPointer<Pair>(new Pair("lmr", tr("left-middle-right"))));

    QString current_map = getStr("/labwc_config/libinput/device/tapButtonMap");
    int map_index = -1;
    foreach (auto map, maps) {
        ui->tapButtonMap->addItem(map.get()->description(), QVariant(map.get()->value()));
        ++map_index;
        if (current_map == map.get()->value()) {
            ui->tapButtonMap->setCurrentIndex(map_index);
        }
    }

    /*
     * Tap And Drag
     *
     * Most devices have tap-and-drag enabled by default.
     *
     * Ref:
     *   - https://wayland.freedesktop.org/libinput/doc/latest/tapping.html#tapndrag
     */
    settingsAddXmlBoo("/labwc_config/libinput/device/tapAndDrag", true);
    ui->tapAndDrag->setChecked(getBool("/labwc_config/libinput/device/tapAndDrag"));

    /*
     * Drag Lock
     *
     * We disable this when tapAndDrag is unchecked.
     */
    settingsAddXmlBoo("/labwc_config/libinput/device/dragLock", false);
    ui->dragLock->setChecked(getBool("/labwc_config/libinput/device/dragLock"));
    ui->dragLock->setEnabled(ui->tapAndDrag->isChecked());
    connect(ui->tapAndDrag, &QCheckBox::toggled, this, [this](bool checked) {
        ui->dragLock->setEnabled(checked && ui->tapAndDrag->isEnabled());
    });

    /*
     * Three Finger Drag
     *
     * Ref:
     *   - https://wayland.freedesktop.org/libinput/doc/latest/drag-3fg.html#drag-3fg
     */
    settingsAddXmlBoo("/labwc_config/libinput/device/threeFingerDrag", false);
    ui->threeFingerDrag->setChecked(getBool("/labwc_config/libinput/device/threeFingerDrag"));

    /* Middle Emulation */
    settingsAddXmlBoo("/labwc_config/libinput/device/middleEmulation", false);
    ui->middleEmulation->setChecked(getBool("/labwc_config/libinput/device/middleEmulation"));

    /* Disable While Typing */
    settingsAddXmlBoo("/labwc_config/libinput/device/disableWhileTyping", true);
    ui->disableWhileTyping->setChecked(getBool("/labwc_config/libinput/device/disableWhileTyping"));

    /* Click Method */
    settingsAddXmlStr("/labwc_config/libinput/device/clickMethod", "none");
    QVector<QSharedPointer<Pair>> clickmethods;
    clickmethods.append(QSharedPointer<Pair>(new Pair("none", tr("None"))));
    clickmethods.append(QSharedPointer<Pair>(new Pair("buttonAreas", tr("Button Area"))));
    clickmethods.append(QSharedPointer<Pair>(new Pair("clickFinger", tr("Clickfinger"))));

    QString current_clickmethod = getStr("/labwc_config/libinput/device/clickMethod");
    int clickmethod_index = -1;
    foreach (auto clickmethod, clickmethods) {
        ui->clickMethod->addItem(clickmethod.get()->description(),
                                 QVariant(clickmethod.get()->value()));
        ++clickmethod_index;
        if (current_clickmethod == clickmethod.get()->value()) {
            ui->clickMethod->setCurrentIndex(clickmethod_index);
        }
    }

    /* Scroll Method */
    settingsAddXmlStr("/labwc_config/libinput/device/scrollMethod", "twoFinger");
    QVector<QSharedPointer<Pair>> scrollmethods;
    scrollmethods.append(QSharedPointer<Pair>(new Pair("twoFinger", tr("Two Finger"))));
    scrollmethods.append(QSharedPointer<Pair>(new Pair("edge", tr("Edge"))));
    scrollmethods.append(QSharedPointer<Pair>(new Pair("onbutton", tr("On Button"))));
    scrollmethods.append(QSharedPointer<Pair>(new Pair("none", tr("None"))));

    QString current_scrollmethod = getStr("/labwc_config/libinput/device/scrollMethod");
    int scrollmethod_index = -1;
    foreach (auto scrollmethod, scrollmethods) {
        ui->scrollMethod->addItem(scrollmethod.get()->description(),
                                  QVariant(scrollmethod.get()->value()));
        ++scrollmethod_index;
        if (current_scrollmethod == scrollmethod.get()->value()) {
            ui->scrollMethod->setCurrentIndex(scrollmethod_index);
        }
    }

    /* Scroll Button */
    settingsAddXmlInt("/labwc_config/libinput/device/scrollButton", 0);
    ui->scrollButton->addItem(tr("Default"), 0);
    ui->scrollButton->addItem(tr("Middle (274)"), 274);
    ui->scrollButton->addItem(tr("Side / Back (275)"), 275);
    ui->scrollButton->addItem(tr("Extra / Forward (276)"), 276);
    ui->scrollButton->addItem(tr("Left (272)"), 272);
    ui->scrollButton->addItem(tr("Right (273)"), 273);
    ui->scrollButton->addItem(tr("Forward (277)"), 277);
    ui->scrollButton->addItem(tr("Back (278)"), 278);
    ui->scrollButton->addItem(tr("Task (279)"), 279);
    const int current_scrollbtn = getInt("/labwc_config/libinput/device/scrollButton");
    selectScrollButtonCombo(ui->scrollButton, current_scrollbtn == LAB_INVALID ? 0 : current_scrollbtn);
    const bool onBtn = !current_scrollmethod.compare(QStringLiteral("onbutton"),
                                                     Qt::CaseInsensitive);
    ui->label_scrollButton->setEnabled(onBtn);
    ui->scrollButton->setEnabled(onBtn);

    /*
     * Send Events Mode
     *
     * Note: We cannot support 'No' until the device="" option is supported because otherwise all
     * devices (including keyboard) will be disabled which is unlikely to be the desired outcome.
     */
    settingsAddXmlStr("/labwc_config/libinput/device/sendEventsMode", "yes");
    QVector<QSharedPointer<Pair>> sendeventsmodes;
    sendeventsmodes.append(QSharedPointer<Pair>(new Pair("yes", tr("Enabled"))));
    sendeventsmodes.append(QSharedPointer<Pair>(
            new Pair("disabledOnExternalMouse", tr("Disable with external mouse"))));

    QString current_sendeventsmode = getStr("/labwc_config/libinput/device/sendEventsMode");
    int sendeventsmode_index = -1;
    foreach (auto sendeventsmode, sendeventsmodes) {
        ui->sendEventsMode->addItem(sendeventsmode.get()->description(),
                                    QVariant(sendeventsmode.get()->value()));
        ++sendeventsmode_index;
        if (current_sendeventsmode == sendeventsmode.get()->value()) {
            ui->sendEventsMode->setCurrentIndex(sendeventsmode_index);
        }
    }

    /* Scroll Factor */
    settingsAddXmlFlt("/labwc_config/libinput/device/scrollFactor", 1.0f);
    ui->scrollFactor->setValue(getFloat("/labwc_config/libinput/device/scrollFactor"));

    for (auto curve : m_curves) {
        curve->activate();
    }

    m_extraProfiles = loadExtraLibinputProfiles();
    m_deletedProfiles.clear();
    m_usedMultiProfiles = hasMultipleLibinputDevices() || !m_extraProfiles.isEmpty();
    if (hasMultipleLibinputDevices()) {
        m_defaultProfile = loadDefaultLibinputProfile();
        applyProfileToUi(m_defaultProfile);
    } else {
        m_defaultProfile = captureUiProfile(QStringLiteral("default"));
        updateTouchpadWidgetsState(m_defaultProfile.category);
    }
    m_savedDefaultProfile = m_defaultProfile;
    m_defaultDirty = false;

    const QSignalBlocker blocker(ui->deviceProfileCombo);
    ui->deviceProfileCombo->clear();
    ui->deviceProfileCombo->addItem(tr("Default (all devices)"), QStringLiteral("default"));
    for (const LibinputDeviceProfile &p : m_extraProfiles) {
        ui->deviceProfileCombo->addItem(p.category, p.category);
    }
    ui->deviceProfileCombo->setCurrentIndex(0);
    m_currentProfileIndex = 0;
    ui->removeProfileButton->setEnabled(false);
}

LibinputDeviceProfile Mouse::captureUiProfile(const QString &category) const
{
    LibinputDeviceProfile p;
    p.category = category;
    p.naturalScroll = ui->naturalScroll->isChecked();
    p.leftHanded = ui->leftHanded->isChecked();
    p.pointerSpeed = static_cast<float>(ui->pointerSpeed->value()) / 10.0f;
    p.accelProfile = DATA(ui->accelProfile);
    p.tap = ui->tap->isChecked();
    p.tapButtonMap = DATA(ui->tapButtonMap);
    p.tapAndDrag = ui->tapAndDrag->isChecked();
    p.dragLock = ui->dragLock->isChecked();
    p.threeFingerDrag = ui->threeFingerDrag->isChecked();
    p.middleEmulation = ui->middleEmulation->isChecked();
    p.disableWhileTyping = ui->disableWhileTyping->isChecked();
    p.clickMethod = DATA(ui->clickMethod);
    p.scrollMethod = DATA(ui->scrollMethod);
    p.scrollButton = ui->scrollButton->currentData().toInt();
    p.sendEventsMode = DATA(ui->sendEventsMode);
    p.scrollFactor = static_cast<float>(ui->scrollFactor->value());
    return p;
}

static void selectComboByData(QComboBox *combo, const QString &value)
{
    for (int i = 0; i < combo->count(); ++i) {
        if (!combo->itemData(i).toString().compare(value, Qt::CaseInsensitive)) {
            combo->setCurrentIndex(i);
            return;
        }
    }
}

void Mouse::updateTouchpadWidgetsState(const QString &category)
{
    const bool pointerOnly = isPointerOnlyProfileCategory(category);
    const bool touchpadEnabled = !pointerOnly;
    const bool isTouch = !category.trimmed().compare(QStringLiteral("touch"), Qt::CaseInsensitive);

    ui->label_sendEventsMode->setEnabled(touchpadEnabled);
    ui->sendEventsMode->setEnabled(touchpadEnabled);
    ui->label_tapButtonMap->setEnabled(touchpadEnabled);
    ui->tapButtonMap->setEnabled(touchpadEnabled);
    ui->label_clickMethod->setEnabled(touchpadEnabled);
    ui->clickMethod->setEnabled(touchpadEnabled);
    ui->tap->setEnabled(touchpadEnabled);
    ui->tapAndDrag->setEnabled(touchpadEnabled);
    ui->dragLock->setEnabled(touchpadEnabled && ui->tapAndDrag->isChecked());
    ui->threeFingerDrag->setEnabled(touchpadEnabled);
    ui->disableWhileTyping->setEnabled(touchpadEnabled);
    ui->label_scrollMethod->setEnabled(!isTouch);
    ui->scrollMethod->setEnabled(!isTouch);
    const bool onBtn = !isTouch
            && !ui->scrollMethod->currentData().toString().compare(QStringLiteral("onbutton"),
                                                                   Qt::CaseInsensitive);
    ui->label_scrollButton->setEnabled(onBtn);
    ui->scrollButton->setEnabled(onBtn);
}

void Mouse::applyProfileToUi(const LibinputDeviceProfile &p)
{
    ui->naturalScroll->setChecked(p.naturalScroll);
    ui->leftHanded->setChecked(p.leftHanded);
    ui->pointerSpeed->setValue(qRound(p.pointerSpeed * 10.0f));
    selectComboByData(ui->accelProfile, p.accelProfile);
    ui->tap->setChecked(p.tap);
    selectComboByData(ui->tapButtonMap, p.tapButtonMap);
    ui->tapAndDrag->setChecked(p.tapAndDrag);
    ui->dragLock->setChecked(p.dragLock);
    ui->threeFingerDrag->setChecked(p.threeFingerDrag);
    ui->middleEmulation->setChecked(p.middleEmulation);
    ui->disableWhileTyping->setChecked(p.disableWhileTyping);
    selectComboByData(ui->clickMethod, p.clickMethod);
    selectComboByData(ui->scrollMethod, p.scrollMethod);
    selectScrollButtonCombo(ui->scrollButton, p.scrollButton);
    selectComboByData(ui->sendEventsMode, p.sendEventsMode);
    ui->scrollFactor->setValue(p.scrollFactor);
    updateTouchpadWidgetsState(p.category);

    const bool custom = ui->accelProfile->currentData().toString() == "custom";
    ui->pointerSpeed->setEnabled(!custom);
    ui->label_pointerSpeed->setEnabled(!custom);
    ui->customCurves->setEnabled(custom && m_currentProfileIndex == 0);
}

void Mouse::onProfileChanged(int newIndex)
{
    if (m_switchingProfile || newIndex < 0 || newIndex == m_currentProfileIndex) {
        return;
    }
    m_switchingProfile = true;

    if (m_currentProfileIndex == 0) {
        LibinputDeviceProfile current = captureUiProfile(QStringLiteral("default"));
        if (!current.hasSameValues(m_defaultProfile)) {
            m_defaultProfile = current;
            m_defaultDirty = true;
        }
    } else if (m_currentProfileIndex - 1 < m_extraProfiles.size()) {
        LibinputDeviceProfile &oldP = m_extraProfiles[m_currentProfileIndex - 1];
        LibinputDeviceProfile current = captureUiProfile(oldP.category);
        if (!current.hasSameValues(oldP)) {
            current.xmlNodePtr = oldP.xmlNodePtr;
            current.isNew = oldP.isNew;
            current.dirty = true;
            oldP = current;
        }
    }

    m_currentProfileIndex = newIndex;
    ui->removeProfileButton->setEnabled(newIndex > 0);
    if (newIndex == 0) {
        applyProfileToUi(m_defaultProfile);
    } else if (newIndex - 1 < m_extraProfiles.size()) {
        applyProfileToUi(m_extraProfiles.at(newIndex - 1));
    }

    m_switchingProfile = false;
    emit validityChanged(isValid());
}

void Mouse::addDeviceProfile()
{
    QStringList suggestions = { QStringLiteral("touchpad"), QStringLiteral("non-touch"),
                                QStringLiteral("touch") };
    const QStringList detected = detectInputDeviceNames();
    for (const QString &name : detected) {
        if (!suggestions.contains(name)) {
            suggestions.append(name);
        }
    }
    bool ok = false;
    const QString category = QInputDialog::getItem(
            this, tr("Add Libinput Device Profile"),
            tr("Category (touchpad, non-touch, touch) or exact device name:"), suggestions, 0,
            true, &ok);
    const QString trimmed = category.trimmed();
    if (!ok || trimmed.isEmpty() || !trimmed.compare(QStringLiteral("default"), Qt::CaseInsensitive)) {
        return;
    }

    for (int i = 0; i < m_extraProfiles.size(); ++i) {
        if (!m_extraProfiles.at(i).category.compare(trimmed, Qt::CaseInsensitive)) {
            ui->deviceProfileCombo->setCurrentIndex(i + 1);
            return;
        }
    }

    LibinputDeviceProfile p;
    p.category = trimmed;
    p.scrollMethod = defaultScrollMethodForCategory(trimmed);
    p.isNew = true;
    p.dirty = true;
    m_usedMultiProfiles = true;
    m_extraProfiles.append(p);
    ui->deviceProfileCombo->addItem(trimmed, trimmed);
    ui->deviceProfileCombo->setCurrentIndex(ui->deviceProfileCombo->count() - 1);
}

void Mouse::removeDeviceProfile()
{
    if (m_currentProfileIndex <= 0 || m_currentProfileIndex - 1 >= m_extraProfiles.size()) {
        return;
    }
    const int extraIdx = m_currentProfileIndex - 1;
    if (!m_extraProfiles[extraIdx].isNew && m_extraProfiles[extraIdx].xmlNodePtr) {
        m_deletedProfiles.append(m_extraProfiles[extraIdx].xmlNodePtr);
    }

    m_switchingProfile = true;
    m_extraProfiles.removeAt(extraIdx);
    ui->deviceProfileCombo->removeItem(m_currentProfileIndex);
    m_currentProfileIndex = 0;
    ui->deviceProfileCombo->setCurrentIndex(0);
    ui->removeProfileButton->setEnabled(false);
    applyProfileToUi(m_defaultProfile);
    m_switchingProfile = false;
    emit validityChanged(isValid());
}

bool Mouse::isValid() const
{
    if (m_currentProfileIndex != 0) {
        return true;
    }
    if (ui->accelProfile->currentData().toString() != "custom") {
        return true;
    }
    for (auto curve : m_curves) {
        if (!curve->isValid()) {
            return false;
        }
    }
    return true;
}

void Mouse::onApply()
{
    if (!isValid()) {
        return;
    }

    const bool multi = m_usedMultiProfiles || hasMultipleLibinputDevices()
            || !m_extraProfiles.isEmpty() || !m_deletedProfiles.isEmpty();
    if (multi) {
        m_usedMultiProfiles = true;
    }

    if (m_currentProfileIndex == 0) {
        if (ui->accelProfile->currentData().toString() == "custom") {
            for (auto curve : m_curves) {
                curve->onApply();
            }
        }
        if (multi) {
            LibinputDeviceProfile updated = captureUiProfile(QStringLiteral("default"));
            saveDefaultLibinputProfile(updated, m_savedDefaultProfile);
            m_defaultProfile = updated;
            m_savedDefaultProfile = updated;
        } else {
            /* ~/.config/labwc/rc.xml */
            setBool("/labwc_config/libinput/device/naturalScroll", ui->naturalScroll->isChecked());
            setBool("/labwc_config/libinput/device/leftHanded", ui->leftHanded->isChecked());
            if (ui->accelProfile->currentData().toString() != "custom") {
                setFloat("/labwc_config/libinput/device/pointerSpeed",
                         ui->pointerSpeed->value() / 10.0);
            }
            setStr("/labwc_config/libinput/device/accelProfile", DATA(ui->accelProfile));
            setBool("/labwc_config/libinput/device/tap", ui->tap->isChecked());
            setStr("/labwc_config/libinput/device/tapButtonMap", DATA(ui->tapButtonMap));
            setBool("/labwc_config/libinput/device/tapAndDrag", ui->tapAndDrag->isChecked());
            setBool("/labwc_config/libinput/device/dragLock", ui->dragLock->isChecked());
            setBool("/labwc_config/libinput/device/threeFingerDrag",
                    ui->threeFingerDrag->isChecked());
            setBool("/labwc_config/libinput/device/middleEmulation",
                    ui->middleEmulation->isChecked());
            setBool("/labwc_config/libinput/device/disableWhileTyping",
                    ui->disableWhileTyping->isChecked());
            setStr("/labwc_config/libinput/device/clickMethod", DATA(ui->clickMethod));
            setStr("/labwc_config/libinput/device/scrollMethod", DATA(ui->scrollMethod));
            const int scrollBtn = ui->scrollButton->currentData().toInt();
            if (!ui->scrollMethod->currentData().toString().compare(QStringLiteral("onbutton"),
                                                                    Qt::CaseInsensitive)
                && scrollBtn > 0) {
                setInt("/labwc_config/libinput/device/scrollButton", scrollBtn);
            } else if (xml_node_exists("/labwc_config/libinput/device/scrollButton")) {
                settingsRemoveXml("/labwc_config/libinput/device/scrollButton");
                settingsAddXmlInt("/labwc_config/libinput/device/scrollButton", 0);
            }
            setStr("/labwc_config/libinput/device/sendEventsMode", DATA(ui->sendEventsMode));
            setFloat("/labwc_config/libinput/device/scrollFactor", ui->scrollFactor->value());
            m_defaultProfile = captureUiProfile(QStringLiteral("default"));
            m_savedDefaultProfile = m_defaultProfile;
        }
        m_defaultDirty = false;
    } else {
        if (m_currentProfileIndex - 1 < m_extraProfiles.size()) {
            LibinputDeviceProfile &active = m_extraProfiles[m_currentProfileIndex - 1];
            LibinputDeviceProfile updated = captureUiProfile(active.category);
            if (!updated.hasSameValues(active)) {
                updated.xmlNodePtr = active.xmlNodePtr;
                updated.isNew = active.isNew;
                updated.dirty = true;
                active = updated;
            }
        }
        if (m_defaultDirty || !m_defaultProfile.hasSameValues(m_savedDefaultProfile)) {
            if (!m_defaultProfile.accelProfile.compare(QStringLiteral("custom"),
                                                      Qt::CaseInsensitive)) {
                for (auto curve : m_curves) {
                    curve->onApply();
                }
            }
            saveDefaultLibinputProfile(m_defaultProfile, m_savedDefaultProfile);
            m_savedDefaultProfile = m_defaultProfile;
            m_defaultDirty = false;
        }
    }

    saveExtraLibinputProfiles(m_extraProfiles, m_deletedProfiles);

    /* ~/.config/labwc/environment */
    setStr("XCURSOR_THEME", TEXT(ui->cursorTheme));
    setInt("XCURSOR_SIZE", ui->cursorSize->value());
}
