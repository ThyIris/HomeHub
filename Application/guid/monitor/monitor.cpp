#include "monitor.h"
#include "ui_monitor.h"

#include <QGraphicsOpacityEffect>
#include <QTimer>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QDateTime>
#include <QDir>

#include "../../common/jsonrpc.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"

Monitor::Monitor(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Monitor)
{
    setAttribute(Qt::WA_TranslucentBackground);
    ui->setupUi(this);
    connect(ui->captureBtn, &QPushButton::toggled, this, &Monitor::onCaptureBtnToggled);
    ui->frame->hide();

    connect(ui->closeBtn, &QPushButton::clicked, this, [this, parent](){
        int ret;
        extern int guid_socket_fd;
        extern sqlite3 *db;

        if (parent)
            parent->show();
        this->hide();

        ret = CJson_SocketSend(VIDEOD_VIDEO_RECORD_OBJECT_NAME, "",
                               VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, "",
                               VIDEOD_PARAM_DISPLAY_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_RECORD_TO_PLAY_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    });

    auto *effect = qobject_cast<QGraphicsOpacityEffect *>(ui->captureBtn->graphicsEffect());
    if(effect){
        effect->setOpacity(0.7);
        auto *anim = new QPropertyAnimation(effect, "opacity", ui->captureBtn);
        anim->setDuration(100); // 按下/松开过渡时间（ms）
        anim->setEasingCurve(QEasingCurve::OutQuad);

        QObject::disconnect(ui->captureBtn, &QPushButton::pressed, nullptr, nullptr);
        QObject::disconnect(ui->captureBtn, &QPushButton::released, nullptr, nullptr);

        connect(ui->captureBtn, &QPushButton::pressed, this, [anim, effect]() {
            anim->stop();
            anim->setStartValue(effect->opacity()); // 从当前透明度出发，中途松开不跳变
            anim->setEndValue(0.4);
            anim->start();
        });

        connect(ui->captureBtn, &QPushButton::released, this, [anim, effect]() {
            anim->stop();
            anim->setStartValue(effect->opacity());
            anim->setEndValue(0.7);
            anim->start();
        });
    }
}

Monitor::~Monitor()
{
    delete ui;
}

void Monitor::onCaptureBtnToggled(bool checked)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;

    if(checked){
        ui->frame->show();

        const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
        const QString fullPath = QDir(QString::fromUtf8(VIDEOD_VIDEO_RECORD_ACTION_PIC_PATH))
                                     .filePath(ts + QStringLiteral(".avi"));

        // 必须用具名 QByteArray 变量保存生命周期，直到 C 接口调用结束
        const QByteArray pathBytes = fullPath.toLocal8Bit(); // 若文件系统/路径用 UTF-8，可改用 toUtf8()
        const char *cPath = pathBytes.constData();

        ret = CJson_SocketSend(VIDEOD_VIDEO_RECORD_OBJECT_NAME, (char *)cPath,
                               VIDEOD_PARAM_START,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    }
    else{
        ui->frame->hide();

        ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, "",
                               VIDEOD_PARAM_DISPLAY_MODE | VIDEOD_PARAM_START,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_RECORD_TO_PLAY_MODE | VIDEOD_PARAM_START,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    }
}

