#include "camera.h"
#include "ui_camera.h"

#include <QDateTime>
#include <QDir>

#include "../../common/jsonrpc.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"

Camera::Camera(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Camera)
{
    setAttribute(Qt::WA_TranslucentBackground);
    ui->setupUi(this);
    connect(ui->albumBtn, &QPushButton::clicked, this, &Camera::onAlbumBtnClicked);
    connect(ui->captureBtn, &QPushButton::clicked, this, &Camera::onCaptureBtnClicked);

    connect(ui->closeBtn, &QPushButton::clicked, this, [this, parent](){
        int ret;
        extern int guid_socket_fd;
        extern sqlite3 *db;

        ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, "",
                                VIDEOD_PARAM_DISPLAY_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        if (parent)
            parent->show();
        this->hide();
    });
}

Camera::~Camera()
{
    delete ui;
}

void Camera::onCaptureBtnClicked()
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;

    const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString fullPath = QDir(QString::fromUtf8(VIDEOD_CAMERA_ACTION_PIC_PATH))
                                 .filePath(ts + QStringLiteral(".jpg"));

    // 必须用具名 QByteArray 变量保存生命周期，直到 C 接口调用结束
    const QByteArray pathBytes = fullPath.toLocal8Bit(); // 若文件系统/路径用 UTF-8，可改用 toUtf8()
    const char *cPath = pathBytes.constData();

    ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, (char *)cPath,
                           VIDEOD_PARAM_CAPTURE_LOCAL_MODE | VIDEOD_PARAM_START,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}


void Camera::onAlbumBtnClicked()
{
    emit showAlbum();
}

