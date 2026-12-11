#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QTimer>
#include <QDateTime>
#include <QLocale>

#include "settings/settings.h"
#include "sensor/sensor.h"
#include "ctrl/ctrl.h"
#include "notes/note.h"
#include "music/music.h"
#include "record/record.h"
#include "camera/camera.h"
#include "monitor/monitor.h"
#include "album/album.h"
#include "video/video.h"
#include "datatransfer/datatransfer.h"
#include "calendar/calendar.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyWallpaper();

    Ui::Widget *ui;
    QTimer *Timer_1s; // 周期性定时器指针
    bool m_isPressing = false;          // 是否按下
    bool m_isDragging = false;          // 是否已进入滑动状态
    QPoint m_pressPos;                  // 按下时的全局坐标
    QPoint m_gridOriginPos;             // gridContainer 的初始位置
    QPropertyAnimation *m_bounceAnim = nullptr; // 回弹动画

    Settings *settings;
    Sensor *sensor;
    Ctrl *ctrl;
    Note *note;
    Music *music;
    Record *record;
    Camera *camera;
    Monitor *monitor;
    Album *album;
    Video *video;
    Calendar *calendar;
    DataTransfer *datatransfer;

    enum {
        NONE=0,
        MUSIC,
        RECORD,
        MONITOR,
        VIDEO,
        CAMERA
    } last_audio_mode,last_fb_mode;

    QThread *m_recvThread = nullptr;
    std::atomic_bool m_recvRunning{false};

signals:
    void LightStripOn(bool on);
    void MusicOn(bool on);
};
#endif // WIDGET_H
