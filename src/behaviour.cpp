#include "behaviour.h"
#include <QVectorIterator>
#include <libxml/tree.h>
#include "find-themes.h"
#include "macros.h"
#include "pair.h"
#include "settings.h"
#include "xml-utils.h"
#include "xml.h"
#include "./ui_behaviour.h"

Behaviour::Behaviour(QWidget *parent) : QWidget(parent), ui(new Ui::pageBehaviour)
{
    ui->setupUi(this);
}

Behaviour::~Behaviour()
{
    delete ui;
}

void Behaviour::activate()
{
    /* Placement Policy */
    settingsAddXmlStr("/labwc_config/placement/policy", "cascade");
    ui->placementPolicy->setToolTip(tr("Placement policy for new windows"));
    QVector<QSharedPointer<Pair>> policies;
    policies.append(QSharedPointer<Pair>(new Pair("automatic", tr("Automatic"))));
    policies.append(QSharedPointer<Pair>(new Pair("cascade", tr("Cascade"))));
    policies.append(QSharedPointer<Pair>(new Pair("center", tr("Center"))));
    policies.append(QSharedPointer<Pair>(new Pair("cursor", tr("Cursor"))));

    QString current = getStr("/labwc_config/placement/policy");
    int index = -1;
    foreach (auto policy, policies) {
        ui->placementPolicy->addItem(policy.get()->description(), QVariant(policy.get()->value()));
        ++index;
        if (current == policy.get()->value()) {
            ui->placementPolicy->setCurrentIndex(index);
        }
    }

    /* Focus Follow Mouse */
    settingsAddXmlBoo("/labwc_config/focus/followMouse", false);
    ui->followMouse->setChecked(getBool("/labwc_config/focus/followMouse"));
    ui->followMouse->setToolTip(tr("Focus is given to window under mouse cursor"));

    /* Focus Requires Movement */
    settingsAddXmlBoo("/labwc_config/focus/followMouseRequiresMovement", false);
    ui->followMouseRequiresMovement->setChecked(
            getBool("/labwc_config/focus/followMouseRequiresMovement"));
    ui->followMouseRequiresMovement->setToolTip(
            tr("Requires cursor movement if followMouse is enabled"));
    ui->followMouseRequiresMovement->setEnabled(ui->followMouse->isChecked());
    connect(ui->followMouse, &QCheckBox::toggled, ui->followMouseRequiresMovement,
            &QWidget::setEnabled);

    /* Raise on Focus */
    settingsAddXmlBoo("/labwc_config/focus/raiseOnFocus", false);
    ui->raiseOnFocus->setChecked(getBool("/labwc_config/focus/raiseOnFocus"));
    ui->raiseOnFocus->setToolTip(tr("Raise window to front when focused"));
    ui->raiseOnFocus->setEnabled(ui->followMouse->isChecked());
    connect(ui->followMouse, &QCheckBox::toggled, ui->raiseOnFocus,
            &QWidget::setEnabled);

    /* Raise on Focus Delay */
    settingsAddXmlInt("/labwc_config/focus/raiseOnFocusDelay", 0);
    ui->raiseOnFocusDelay->setValue(getInt("/labwc_config/focus/raiseOnFocusDelay"));
    ui->delayLabel->setEnabled(ui->followMouse->isChecked());
    ui->raiseOnFocusDelay->setEnabled(ui->followMouse->isChecked());
    ui->raiseOnFocusDelay->setToolTip(
                           tr("Delay before raising the window"));
    // Update delay controls based on both conditions
    auto updateDelayControls = [this]() {
        bool enabled = ui->followMouse->isChecked() && ui->raiseOnFocus->isChecked();
        ui->delayLabel->setEnabled(enabled);
        ui->raiseOnFocusDelay->setEnabled(enabled);
    };
    connect(ui->followMouse, &QCheckBox::toggled, this, updateDelayControls);
    connect(ui->raiseOnFocus, &QCheckBox::toggled, this, updateDelayControls);

    /* Gap (Core) */
    settingsAddXmlInt("/labwc_config/core/gap", 0);
    ui->gap->setValue(getInt("/labwc_config/core/gap"));
    ui->gap->setToolTip(
            tr("Distance between windows and output edges when using movement actions"));

    /* Snapping Corner Range */
    settingsAddXmlInt("/labwc_config/snapping/cornerRange", 50);
    ui->snapCornerRange->setValue(getInt("/labwc_config/snapping/cornerRange"));
    ui->snapCornerRange->setToolTip(tr(""));

    /* Show Overlay */
    settingsAddXmlBoo("/labwc_config/snapping/overlay/enabled", true);
    ui->showOverlay->setChecked(getBool("/labwc_config/snapping/overlay/enabled"));
    ui->showOverlay->setToolTip(tr("Show an overlay when snapping a window to an output edge"));

    /* Snapping Range & Overlay Delay (attribute-based XML) */
    m_origRangeInner = 10;
    m_origRangeOuter = 10;
    m_origDelayInner = 500;
    m_origDelayOuter = 500;
    m_origPromptCommand.clear();
    if (xmlDoc *doc = xml_get_doc()) {
        xmlNode *root = xmlDocGetRootElement(doc);
        if (xmlNode *snapNode = XmlUtils::findChildElement(root, "snapping")) {
            if (xmlNode *rangeNode = XmlUtils::findChildElement(snapNode, "range")) {
                bool ok = false;
                const int inner = XmlUtils::getAttrOrChildText(rangeNode, "inner").toInt(&ok);
                if (ok) {
                    m_origRangeInner = inner;
                }
                const int outer = XmlUtils::getAttrOrChildText(rangeNode, "outer").toInt(&ok);
                if (ok) {
                    m_origRangeOuter = outer;
                }
            }
            if (xmlNode *overlayNode = XmlUtils::findChildElement(snapNode, "overlay")) {
                if (xmlNode *delayNode = XmlUtils::findChildElement(overlayNode, "delay")) {
                    bool ok = false;
                    const int inner =
                            XmlUtils::getAttrOrChildText(delayNode, "inner").toInt(&ok);
                    if (ok) {
                        m_origDelayInner = inner;
                    }
                    const int outer =
                            XmlUtils::getAttrOrChildText(delayNode, "outer").toInt(&ok);
                    if (ok) {
                        m_origDelayOuter = outer;
                    }
                }
            }
        }
        if (xmlNode *coreNode = XmlUtils::findChildElement(root, "core")) {
            m_origPromptCommand = XmlUtils::getAttrOrChildText(coreNode, "promptCommand");
        }
    }
    ui->snapRangeInner->setValue(m_origRangeInner);
    ui->snapRangeOuter->setValue(m_origRangeOuter);
    ui->snapOverlayDelayInner->setValue(m_origDelayInner);
    ui->snapOverlayDelayOuter->setValue(m_origDelayOuter);
    ui->promptCommand->setText(m_origPromptCommand);

    /* Maximize On Top */
    settingsAddXmlBoo("/labwc_config/snapping/topMaximize", true);
    ui->topMaximize->setChecked(getBool("/labwc_config/snapping/topMaximize"));
    ui->topMaximize->setToolTip(tr("Maximize instead of snapping on top edge"));

    /* Notify Clients */
    settingsAddXmlStr("/labwc_config/snapping/notifyClient", "always");
    ui->notifyClients->setToolTip(tr("Snapping windows can trigger corresponding\ntiling events "
                                     "for native Wayland applications"));
    QVector<QSharedPointer<Pair>> notifyclients;
    notifyclients.append(QSharedPointer<Pair>(new Pair("always", tr("Always"))));
    notifyclients.append(QSharedPointer<Pair>(new Pair("region", tr("Only on regions"))));
    notifyclients.append(QSharedPointer<Pair>(new Pair("edge", tr("Only on edges"))));
    notifyclients.append(QSharedPointer<Pair>(new Pair("never", tr("Never"))));

    QString current_notifyclientvalue = getStr("/labwc_config/snapping/notifyClient");
    int notifyclientvalue_index = -1;
    foreach (auto notifyclientvalue, notifyclients) {
        ui->notifyClients->addItem(notifyclientvalue.get()->description(),
                                   QVariant(notifyclientvalue.get()->value()));
        ++notifyclientvalue_index;
        if (current_notifyclientvalue == notifyclientvalue.get()->value()) {
            ui->notifyClients->setCurrentIndex(notifyclientvalue_index);
        }
    }

    // clang-format off

    /* Resistance: Screen Edge Strength */
    settingsAddXmlInt("/labwc_config/resistance/screenEdgeStrength", 20);
    ui->screenEdgeStrength->setValue(getInt("/labwc_config/resistance/screenEdgeStrength"));
    ui->screenEdgeStrength->setToolTip(tr("Resist interactive moves and resizes of a window\n across screen edges"));

    /* Window Edge Strength */
    settingsAddXmlInt("/labwc_config/resistance/windowEdgeStrength", 20);
    ui->windowEdgeStrength->setValue(getInt("/labwc_config/resistance/windowEdgeStrength"));
    ui->windowEdgeStrength->setToolTip(tr("Resist interactive moves and resizes of a window\n across the edges of any other window"));

    /* resistance UnSnap Treshold */
    settingsAddXmlInt("/labwc_config/resistance/unSnapTreshold", 20);
    ui->unSnapTreshold->setValue(getInt("/labwc_config/resistance/unSnapTreshold"));
    ui->unSnapTreshold->setToolTip(tr("Movement of cursor required for a tiled or maximized window to be moved"));

    /* resistance UnMaximizeTreshold */
    settingsAddXmlInt("/labwc_config/resistance/unMaximizeTreshold", 150);
    ui->unMaximizeTreshold->setValue(getInt("/labwc_config/resistance/unMaximizeTreshold"));
    ui->unMaximizeTreshold->setToolTip(tr("One-dimensional movement of cursor required for\na vertically or horizontally maximized window to be moved"));

    /* Resize: drawContents */
    settingsAddXmlBoo("/labwc_config/resize/drawContents", true);
    ui->drawContents->setChecked(getBool("/labwc_config/resize/drawContents"));
    ui->drawContents->setToolTip(tr("Application redraws its contents while resizing.\nIf "
                                    "disabled, an outlined rectangle is shown"));

    /* Resize: Corner Range */
    settingsAddXmlInt("/labwc_config/resize/cornerRange", 8);
    ui->resizeCornerRange->setValue(getInt("/labwc_config/resize/cornerRange"));
    ui->resizeCornerRange->setToolTip(
            tr("Size of corner regions to which all 'Corner' mousebinds contexts apply\n as well "
               "size of border region for which mouse resizing will apply in any direction."));

    /* Resize: Minimum Area */
    settingsAddXmlInt("/labwc_config/resize/minimumArea", 8);
    ui->resizeMinimumArea->setValue(getInt("/labwc_config/resize/minimumArea"));
    ui->resizeMinimumArea->setToolTip(tr("Specify the thickness of border grab areas for the\n"
                                         "purposes of resizing windows"));

    // clang-format on

    /* Show Popup */
    settingsAddXmlStr("/labwc_config/resize/popupShow", "never");
    ui->popupShow->setToolTip(
            tr("Show a small indicator on top of the window when resizing or moving"));
    QVector<QSharedPointer<Pair>> resizeShowPopup;
    resizeShowPopup.append(QSharedPointer<Pair>(new Pair("never", tr("Never"))));
    resizeShowPopup.append(QSharedPointer<Pair>(new Pair("always", tr("Always"))));
    resizeShowPopup.append(QSharedPointer<Pair>(new Pair("nonpixel", tr("Nonpixel"))));

    QString current_popupValue = getStr("/labwc_config/resize/popupShow");
    int popupValue_index = -1;
    foreach (auto popupValue, resizeShowPopup) {
        ui->popupShow->addItem(popupValue.get()->description(),
                               QVariant(popupValue.get()->value()));
        ++popupValue_index;
        if (current_popupValue == popupValue.get()->value()) {
            ui->popupShow->setCurrentIndex(popupValue_index);
        }
    }

    /* Magnifier */
    settingsAddXmlInt("/labwc_config/magnifier/width", 400);
    ui->magnifierWidth->setValue(getInt("/labwc_config/magnifier/width"));
    ui->magnifierWidth->setToolTip(tr("For full screen magnifier set to -1"));

    settingsAddXmlInt("/labwc_config/magnifier/height", 400);
    ui->magnifierHeight->setValue(getInt("/labwc_config/magnifier/height"));
    ui->magnifierHeight->setToolTip(tr("For full screen magnifier set to -1"));

    settingsAddXmlFlt("/labwc_config/magnifier/initScale", 2.0f);
    ui->initScale->setValue(getFloat("/labwc_config/magnifier/initScale"));
    ui->initScale->setToolTip(tr("Initial number of times by which magnified image is scaled"));

    settingsAddXmlFlt("/labwc_config/magnifier/increment", 0.2f);
    ui->increment->setValue(getFloat("/labwc_config/magnifier/increment"));
    ui->increment->setToolTip(tr("Steps for changes on each call to 'ZoomIn' or 'ZoomOut'"));

    settingsAddXmlBoo("/labwc_config/magnifier/useFilter", true);
    ui->useFilter->setChecked(getBool("/labwc_config/magnifier/useFilter"));
    ui->useFilter->setToolTip(tr("Apply a bilinear filter to the magnified image"));

    /* Core & Outputs */
    settingsAddXmlStr("/labwc_config/core/adaptiveSync", "no");
    ui->adaptiveSync->clear();
    ui->adaptiveSync->addItem(tr("Disabled"), QStringLiteral("no"));
    ui->adaptiveSync->addItem(tr("Enabled"), QStringLiteral("yes"));
    ui->adaptiveSync->addItem(tr("Fullscreen only"), QStringLiteral("fullscreen"));
    const QString currentSync = getStr("/labwc_config/core/adaptiveSync");
    for (int i = 0; i < ui->adaptiveSync->count(); ++i) {
        if (!currentSync.compare(ui->adaptiveSync->itemData(i).toString(), Qt::CaseInsensitive)) {
            ui->adaptiveSync->setCurrentIndex(i);
            break;
        }
    }

    settingsAddXmlBoo("/labwc_config/core/allowTearing", false);
    ui->allowTearing->setChecked(getBool("/labwc_config/core/allowTearing"));

    settingsAddXmlBoo("/labwc_config/core/primarySelection", true);
    ui->primarySelection->setChecked(getBool("/labwc_config/core/primarySelection"));

    settingsAddXmlBoo("/labwc_config/core/xwaylandPersistence", false);
    ui->xwaylandPersistence->setChecked(getBool("/labwc_config/core/xwaylandPersistence"));

    settingsAddXmlBoo("/labwc_config/core/autoEnableOutputs", true);
    ui->autoEnableOutputs->setChecked(getBool("/labwc_config/core/autoEnableOutputs"));

    settingsAddXmlBoo("/labwc_config/core/reuseOutputMode", false);
    ui->reuseOutputMode->setChecked(getBool("/labwc_config/core/reuseOutputMode"));

    /* Menu */
    settingsAddXmlBoo("/labwc_config/menu/showIcons", true);
    ui->menuShowIcons->setChecked(getBool("/labwc_config/menu/showIcons"));

    settingsAddXmlInt("/labwc_config/menu/ignoreButtonReleasePeriod", 250);
    ui->menuIgnoreButtonReleasePeriod->setValue(
            getInt("/labwc_config/menu/ignoreButtonReleasePeriod"));
}

void Behaviour::onApply()
{
    setStr("/labwc_config/placement/policy", DATA(ui->placementPolicy));
    setBool("/labwc_config/focus/followMouse", ui->followMouse->isChecked());
    setBool("/labwc_config/focus/followMouseRequiresMovement",
            ui->followMouseRequiresMovement->isChecked());
    setBool("/labwc_config/focus/raiseOnFocus", ui->raiseOnFocus->isChecked());
    setInt("/labwc_config/focus/raiseOnFocusDelay", ui->raiseOnFocusDelay->value());
    setInt("/labwc_config/core/gap", ui->gap->value());
    setInt("/labwc_config/snapping/cornerRange", ui->snapCornerRange->value());
    setBool("/labwc_config/snapping/overlay/enabled", ui->showOverlay->isChecked());
    setBool("/labwc_config/snapping/topMaximize", ui->topMaximize->isChecked());
    setStr("/labwc_config/snapping/notifyClient", DATA(ui->notifyClients));
    setInt("/labwc_config/resistance/screenEdgeStrength", ui->screenEdgeStrength->value());
    setInt("/labwc_config/resistance/windowEdgeStrength", ui->windowEdgeStrength->value());
    setInt("/labwc_config/resistance/unSnapTreshold", ui->unSnapTreshold->value());
    setInt("/labwc_config/resistance/unMaximizeTreshold", ui->unMaximizeTreshold->value());
    setBool("/labwc_config/resize/drawContents", ui->drawContents->isChecked());
    setInt("/labwc_config/resize/cornerRange", ui->resizeCornerRange->value());
    setInt("/labwc_config/resize/minimumArea", ui->resizeMinimumArea->value());
    setStr("/labwc_config/resize/popupShow", DATA(ui->popupShow));
    setInt("/labwc_config/magnifier/width", ui->magnifierWidth->value());
    setInt("/labwc_config/magnifier/height", ui->magnifierHeight->value());
    setFloat("/labwc_config/magnifier/initScale", ui->initScale->value());
    setFloat("/labwc_config/magnifier/increment", ui->increment->value());
    setBool("/labwc_config/magnifier/useFilter", ui->useFilter->isChecked());
    setStr("/labwc_config/core/adaptiveSync", DATA(ui->adaptiveSync));
    setBool("/labwc_config/core/allowTearing", ui->allowTearing->isChecked());
    setBool("/labwc_config/core/primarySelection", ui->primarySelection->isChecked());
    setBool("/labwc_config/core/xwaylandPersistence", ui->xwaylandPersistence->isChecked());
    setBool("/labwc_config/core/autoEnableOutputs", ui->autoEnableOutputs->isChecked());
    setBool("/labwc_config/core/reuseOutputMode", ui->reuseOutputMode->isChecked());
    setBool("/labwc_config/menu/showIcons", ui->menuShowIcons->isChecked());
    setInt("/labwc_config/menu/ignoreButtonReleasePeriod",
           ui->menuIgnoreButtonReleasePeriod->value());

    if (xmlDoc *doc = xml_get_doc()) {
        xmlNode *root = xmlDocGetRootElement(doc);
        if (root) {
            const int rInner = ui->snapRangeInner->value();
            const int rOuter = ui->snapRangeOuter->value();
            if (rInner != m_origRangeInner || rOuter != m_origRangeOuter) {
                xmlNode *snapNode = XmlUtils::ensureChildElement(root, "snapping");
                xmlNode *rangeNode = XmlUtils::ensureChildElement(snapNode, "range");
                XmlUtils::removeChildElementsNamed(rangeNode, "inner");
                XmlUtils::removeChildElementsNamed(rangeNode, "outer");
                XmlUtils::setAttrInPlace(rangeNode, "inner",
                                         QString::number(rInner).toUtf8().constData());
                XmlUtils::setAttrInPlace(rangeNode, "outer",
                                         QString::number(rOuter).toUtf8().constData());
                m_origRangeInner = rInner;
                m_origRangeOuter = rOuter;
            }

            const int dInner = ui->snapOverlayDelayInner->value();
            const int dOuter = ui->snapOverlayDelayOuter->value();
            if (dInner != m_origDelayInner || dOuter != m_origDelayOuter) {
                xmlNode *snapNode = XmlUtils::ensureChildElement(root, "snapping");
                xmlNode *overlayNode = XmlUtils::ensureChildElement(snapNode, "overlay");
                xmlNode *delayNode = XmlUtils::ensureChildElement(overlayNode, "delay");
                XmlUtils::removeChildElementsNamed(delayNode, "inner");
                XmlUtils::removeChildElementsNamed(delayNode, "outer");
                XmlUtils::setAttrInPlace(delayNode, "inner",
                                         QString::number(dInner).toUtf8().constData());
                XmlUtils::setAttrInPlace(delayNode, "outer",
                                         QString::number(dOuter).toUtf8().constData());
                m_origDelayInner = dInner;
                m_origDelayOuter = dOuter;
            }

            const QString prompt = ui->promptCommand->text().trimmed();
            if (prompt != m_origPromptCommand) {
                if (prompt.isEmpty()) {
                    if (xmlNode *coreNode = XmlUtils::findChildElement(root, "core")) {
                        XmlUtils::removeAttrCaseInsensitive(coreNode, "promptCommand");
                        XmlUtils::removeChildElementsNamed(coreNode, "promptCommand");
                    }
                } else {
                    xmlNode *coreNode = XmlUtils::ensureChildElement(root, "core");
                    XmlUtils::removeAttrCaseInsensitive(coreNode, "promptCommand");
                    XmlUtils::setChildElementText(coreNode, "promptCommand", prompt);
                }
                m_origPromptCommand = prompt;
            }
        }
    }
}
