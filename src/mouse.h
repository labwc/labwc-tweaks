#ifndef MOUSE_H
#define MOUSE_H
#include <QVector>
#include <QWidget>
#include <array>
#include "libinput-devices.h"

class AccelCurveEditor;

QT_BEGIN_NAMESPACE
namespace Ui {
class pageMouse;
}
QT_END_NAMESPACE

class Mouse : public QWidget
{
    Q_OBJECT

public:
    Mouse(QWidget *parent = nullptr);
    ~Mouse();

    void activate();
    void onApply();
    bool isValid() const;

signals:
    void validityChanged(bool valid);

private:
    LibinputDeviceProfile captureUiProfile(const QString &category) const;
    void applyProfileToUi(const LibinputDeviceProfile &profile);
    void onProfileChanged(int newIndex);
    void addDeviceProfile();
    void removeDeviceProfile();

    Ui::pageMouse *ui;
    std::array<AccelCurveEditor *, 3> m_curves;
    LibinputDeviceProfile m_defaultProfile;
    bool m_defaultDirty = false;
    QVector<LibinputDeviceProfile> m_extraProfiles;
    QVector<void *> m_deletedProfiles;
    int m_currentProfileIndex = 0;
    bool m_switchingProfile = false;
};
#endif // MOUSE_H
