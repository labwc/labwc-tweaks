#include "touchscreen.h"
#include <QStringList>
#include <libxml/tree.h>
#include "libinput-devices.h"
#include "macros.h"
#include "pair.h"
#include "settings.h"
#include "xml-utils.h"
#include "xml.h"
#include "./ui_touchscreen.h"

Touchscreen::Touchscreen(QWidget *parent) : QWidget(parent), ui(new Ui::pageTouchscreen)
{
    ui->setupUi(this);
}

Touchscreen::~Touchscreen()
{
    delete ui;
}

void Touchscreen::activate()
{
    /* Touchscreen Rotation */
    settingsAddXmlStr("/labwc_config/libinput/device/calibrationMatrix", "");
    QVector<QSharedPointer<Pair>> calibrationmatrixes;
    calibrationmatrixes.append(QSharedPointer<Pair>(new Pair("", tr(""))));
    calibrationmatrixes.append(QSharedPointer<Pair>(new Pair("1 0 0 0 1 0", tr("Normal"))));
    calibrationmatrixes.append(QSharedPointer<Pair>(new Pair("0 -1 1 1 0 0", tr("Left"))));
    calibrationmatrixes.append(QSharedPointer<Pair>(new Pair("0 1 0 -1 0 1", tr("Right"))));
    calibrationmatrixes.append(QSharedPointer<Pair>(new Pair("-1 0 1 0 -1 1", tr("Inverted"))));

    QString current_calibrationmatrix = hasMultipleLibinputDevices()
            ? loadDefaultCalibrationMatrix()
            : getStr("/labwc_config/libinput/device/calibrationMatrix");
    m_origCalibrationMatrix = current_calibrationmatrix;
    int calibrationmatrix_index = -1;
    foreach (auto calibrationmatrix, calibrationmatrixes) {
        ui->calibrationMatrix->addItem(calibrationmatrix.get()->description(),
                                       QVariant(calibrationmatrix.get()->value()));
        ++calibrationmatrix_index;
        if (current_calibrationmatrix == calibrationmatrix.get()->value()) {
            ui->calibrationMatrix->setCurrentIndex(calibrationmatrix_index);
        }
    }

    /* <touch> options */
    m_origDeviceName.clear();
    m_origMapToOutput.clear();
    m_origMouseEmulation = false;
    if (xmlDoc *doc = xml_get_doc()) {
        xmlNode *root = xmlDocGetRootElement(doc);
        if (xmlNode *touchNode = XmlUtils::findChildElement(root, "touch")) {
            m_origDeviceName = XmlUtils::getAttrOrChildText(touchNode, "deviceName");
            m_origMapToOutput = XmlUtils::getAttrOrChildText(touchNode, "mapToOutput");
            m_origMouseEmulation = XmlUtils::parseBoolText(
                    XmlUtils::getAttrOrChildText(touchNode, "mouseEmulation"), false);
        }
    }
    ui->touchDeviceName->setPlaceholderText(tr("Optional (e.g. ELAN2514:00)"));
    ui->touchDeviceName->setText(m_origDeviceName);
    ui->touchMapToOutput->setPlaceholderText(tr("Optional (e.g. HDMI-A-1)"));
    ui->touchMapToOutput->setText(m_origMapToOutput);
    ui->touchMouseEmulation->setChecked(m_origMouseEmulation);
}

void Touchscreen::onApply()
{
    const QString cal = DATA(ui->calibrationMatrix);
    if (hasMultipleLibinputDevices()) {
        if (cal != m_origCalibrationMatrix) {
            saveDefaultCalibrationMatrix(cal);
            m_origCalibrationMatrix = cal;
        }
    } else {
        setStr("/labwc_config/libinput/device/calibrationMatrix", cal);
    }

    const QString devName = ui->touchDeviceName->text().trimmed();
    const QString mapOutput = ui->touchMapToOutput->text().trimmed();
    const bool mouseEmu = ui->touchMouseEmulation->isChecked();

    if (devName == m_origDeviceName && mapOutput == m_origMapToOutput
        && mouseEmu == m_origMouseEmulation) {
        return;
    }

    if (xmlDoc *doc = xml_get_doc()) {
        xmlNode *root = xmlDocGetRootElement(doc);
        if (root) {
            xmlNode *touchNode = XmlUtils::ensureChildElement(root, "touch");
            XmlUtils::removeAttrCaseInsensitive(touchNode, "deviceName");
            XmlUtils::removeAttrCaseInsensitive(touchNode, "mapToOutput");
            XmlUtils::removeAttrCaseInsensitive(touchNode, "mouseEmulation");
            XmlUtils::setChildElementText(touchNode, "deviceName", devName, true);
            XmlUtils::setChildElementText(touchNode, "mapToOutput", mapOutput, true);
            XmlUtils::setChildElementText(touchNode, "mouseEmulation",
                                          mouseEmu ? QStringLiteral("yes") : QStringLiteral("no"));
            m_origDeviceName = devName;
            m_origMapToOutput = mapOutput;
            m_origMouseEmulation = mouseEmu;
        }
    }
}
