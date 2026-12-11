#include "widget.h"
#include "ui_widget.h"

#include <QTimer>
#include <QLocale>
#include <QDateTime>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QStyle>
#include <QMouseEvent>
#include <QtMath>
#include <QImageReader>
#include <QFile>
#include <QDir>
#include <QThread>
#include <atomic>

#include "../common/jsonrpc.h"
#include "../common/hub.h"
#include "../common/hub_log.h"

namespace {

int fb_clear_black_by_bpp(void)
{
    static const char *kFbPath = "/dev/fb0";

    int fd = open(kFbPath, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "[fb_clear] open %s: %s\n", kFbPath, strerror(errno));
        return 1;
    }

    struct fb_var_screeninfo v;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &v) < 0) {
        fprintf(stderr, "[fb_clear] FBIOGET_VSCREENINFO: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    struct fb_fix_screeninfo f;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &f) < 0 || f.smem_len == 0) {
        fprintf(stderr, "[fb_clear] FBIOGET_FSCREENINFO failed or smem_len=0\n");
        close(fd);
        return 1;
    }

    void *p = mmap(NULL, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "[fb_clear] mmap: %s\n", strerror(errno));
        close(fd);
        return 1;
    }

    switch (v.bits_per_pixel) {
    case 32: {
        // 32bpp (ARGB8888 / XRGB8888): 黑色像素值 0xFF000000（若无透明通道需求也可写 0x00000000）
        uint32_t *px = static_cast<uint32_t *>(p);
        size_t count = f.smem_len / sizeof(uint32_t);
        uint32_t black = (v.transp.length > 0)
                             ? (0xFFu << v.transp.offset)
                             : 0x00000000u;
        for (size_t i = 0; i < count; ++i) {
            px[i] = black;
        }
        break;
    }
    case 24: {
        // 24bpp (RGB888): 按字节填充 0x00 即可得到黑色
        memset(p, 0x00, f.smem_len);
        break;
    }
    case 16: {
        // 16bpp (RGB565 / ARGB1555): 黑色 RGB 值全为 0，写入 0x0000 即可
        uint16_t *px = static_cast<uint16_t *>(p);
        size_t count = f.smem_len / sizeof(uint16_t);
        for (size_t i = 0; i < count; ++i) {
            px[i] = 0x0000u;
        }
        break;
    }
    case 8:
    case 4:
    case 2:
    case 1:
    default: {
        // 调色板/低位深模式或未知 bpp：直接字节清零
        memset(p, 0x00, f.smem_len);
        break;
    }
    }

    msync(p, f.smem_len, MS_SYNC);
    munmap(p, f.smem_len);
    close(fd);
    return 0;
}

} // namespace

int guid_cmd_socket_fd = -1;
extern int guid_socket_fd;
extern sqlite3 *db;

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
    , Timer_1s(new QTimer(this))
    , settings(new Settings(this))
    , sensor(new Sensor(this))
    , ctrl(new Ctrl(this))
    , note(new Note(this))
    , music(new Music(this))
    , record(new Record(this))
    , camera(new Camera(this))
    , monitor(new Monitor(this))
    , album(new Album(this))
    , video(new Video(this))
    , datatransfer(new DataTransfer(this))
    , calendar(new Calendar(this))
{
    setAttribute(Qt::WA_StyledBackground, true);

    ui->setupUi(this);

    last_audio_mode = NONE;
    last_fb_mode = NONE;

    if (this->album) {
        connect(this->album, &Album::wallpaperChanged, this, [this](const QString &) {
            this->applyWallpaper();
        });
    }
    applyWallpaper();

    if (this->album && this->camera) {
        connect(this->camera, &Camera::showAlbum, this, [this]() {
            this->camera->hide();
            this->album->show();
            this->album->refresh();
            this->album->BackToCamera = true;
        });

        connect(this->album, &Album::backToShowCamera, this, [this]() {
            this->album->hide();
            this->camera->show();
            this->album->BackToCamera = false;
        });
    }

    connect(ui->SettingBtn, &QPushButton::clicked, this, [this](){
        this->settings->show();
        this->hide();
    });

    connect(ui->SensorBtn, &QPushButton::clicked, this, [this](){
        this->sensor->show();
        this->hide();
    });

    connect(ui->CtrlBtn, &QPushButton::clicked, this, [this](){
        this->ctrl->show();
        this->hide();
    });

    connect(ui->NoteBtn, &QPushButton::clicked, this, [this](){
        this->note->initFileSystem();
        this->note->hideEditArea();
        this->note->loadNoteFiles();
        this->note->show();
        this->hide();
        this->note->setupVirtualKeyboard();
    });

    connect(ui->MusicBtn, &QPushButton::clicked, this, [this](){
        if(last_audio_mode != MUSIC){
            this->record->exitRecord();
            this->video->exitVideo();
            last_audio_mode = MUSIC;
        }
        this->music->loadMusicFiles();
        this->music->show();
        this->hide();
    });

    connect(ui->RecordBtn, &QPushButton::clicked, this, [this](){
        if(last_audio_mode != RECORD){
            this->music->exitMusic();
            this->video->exitVideo();
            last_audio_mode = RECORD;
        }
        this->record->loadRecordFiles();
        this->record->show();
        this->hide();
    });

    connect(ui->AlbumBtn, &QPushButton::clicked, this, [this](){
        this->album->show();
        this->hide();
        this->album->refresh();
    });

    connect(ui->VideoBtn, &QPushButton::clicked, this, [this](){
        if(last_fb_mode != VIDEO){
            fb_clear_black_by_bpp();
            last_fb_mode = VIDEO;
        }
        if(last_audio_mode != VIDEO){
            this->music->exitMusic();
            this->record->exitRecord();
            last_audio_mode = VIDEO;
        }
        this->video->show();
        this->video->video_window->show();
        this->video->video_window->raise();
        this->hide();
        this->video->refresh();
    });

    connect(ui->CameraBtn, &QPushButton::clicked, this, [this](){
        int ret;

        if(last_fb_mode != CAMERA){
            fb_clear_black_by_bpp();
            this->video->exitVideo();
            last_fb_mode = CAMERA;
        }

        ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, "",
                               VIDEOD_PARAM_DISPLAY_MODE | VIDEOD_PARAM_START,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
        this->camera->show();
        this->hide();
    });

    connect(ui->MonitorBtn, &QPushButton::clicked, this, [this](){
        int ret;

        if(last_fb_mode != MONITOR){
            fb_clear_black_by_bpp();
            this->video->exitVideo();
            last_fb_mode = MONITOR;
        }
        if(last_audio_mode != MONITOR){
            this->music->exitMusic();
            this->record->exitRecord();
            this->video->exitVideo();
            last_audio_mode = MONITOR;
        }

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

        this->monitor->show();
        this->hide();
    });

    connect(ui->DataTransferBtn, &QPushButton::clicked, this, [this](){
        this->datatransfer->show();
        this->hide();

        bool mounted = this->datatransfer->mountAndInitExternalStorage();
        if(mounted)
            this->datatransfer->refresh();
        else{
            this->datatransfer->noMountedShow();
        }
    });

    connect(ui->CalendarBtn, &QPushButton::clicked, this, [this](){
        this->calendar->refreshDate();
        this->calendar->show();
        this->hide();
        this->calendar->setupVirtualKeyboard();
    });

    Timer_1s->setTimerType(Qt::PreciseTimer);
    Timer_1s->setInterval(1000);
    connect(Timer_1s, &QTimer::timeout, this, [this](){
        const QLocale zhCN(QLocale::Chinese, QLocale::China);
        this->ui->timeLabel->setText(zhCN.toString(QDateTime::currentDateTime(), "yyyy-MM-dd  ddd  HH:mm:ss"));

        int ret;
        static int heartbeats = 0;

        ret = CJson_SocketSend(WATCHDOGD_OBJECT_GUID_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, guid_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
        if(ret < 0)
            HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);
    });
    Timer_1s->start();

    const QLocale zhCN(QLocale::Chinese, QLocale::China);
    this->ui->timeLabel->setText(zhCN.toString(QDateTime::currentDateTime(), "yyyy-MM-dd  ddd  HH:mm:ss"));

    // 每 5 秒查询一次当前连接的 Wi-Fi 状态并刷新标签
    auto *wifiPollTimer = new QTimer(this);
    wifiPollTimer->setInterval(3000);
    connect(wifiPollTimer, &QTimer::timeout, this, [this]() {
        if (!settings) return;
        QString ssid;
        int signalLevel = 0;
        const bool connected = settings->refreshConnectedWifi(ssid, signalLevel);
        QString resPath;

        if(connected){
            switch (signalLevel) {
            case 3:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_strong.png");
                break;
            case 2:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_medium.png");
                break;
            case 1:
            default:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_weak.png");
                break;
            }
        }
        else{
            resPath = QStringLiteral(":/pics/Icons/pics/Icons/no_wifi.png");
        }

        QPixmap pm(resPath);
        if (pm.isNull()) {
            pm = this->style()->standardIcon(QStyle::SP_MessageBoxInformation).pixmap(24, 24);
        }

        if (!pm.isNull()) {
            ui->statusLabel->setPixmap(pm.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            // ui->statusLabel->setFixedSize(24, 24); // 若希望标签固定大小可设；若要随布局自适应则去掉这行
            ui->statusLabel->setAlignment(Qt::AlignCenter);
        }
    });
    wifiPollTimer->start();

    // 启动时先立即刷新一次，不必等第一个 5 秒
    if (settings) {
        QString initSsid;
        int initLevel = 0;
        const bool connected = settings->refreshConnectedWifi(initSsid, initLevel);
        QString resPath;

        if(connected){
            switch (initLevel) {
            case 3:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_strong.png");
                break;
            case 2:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_medium.png");
                break;
            case 1:
            default:
                resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_weak.png");
                break;
            }
        }
        else{
            resPath = QStringLiteral(":/pics/Icons/pics/Icons/no_wifi.webp");
        }

        QPixmap pm(resPath);
        if (pm.isNull()) {
            pm = this->style()->standardIcon(QStyle::SP_MessageBoxInformation).pixmap(24, 24);
        }

        if (!pm.isNull()) {
            ui->statusLabel->setPixmap(pm.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            // ui->statusLabel->setFixedSize(28, 28); // 若希望标签固定大小可设；若要随布局自适应则去掉这行
            ui->statusLabel->setAlignment(Qt::AlignCenter);
        }
    }

    const auto buttons = findChildren<QPushButton *>();
    for (QPushButton *btn : buttons) {
        auto *effect = new QGraphicsOpacityEffect(btn);
        effect->setOpacity(1.0);
        btn->setGraphicsEffect(effect);

        auto *anim = new QPropertyAnimation(effect, "opacity", btn);
        anim->setDuration(100); // 按下/松开过渡时间（ms）
        anim->setEasingCurve(QEasingCurve::OutQuad);

        connect(btn, &QPushButton::pressed, this, [anim, effect]() {
            anim->stop();
            anim->setStartValue(effect->opacity()); // 从当前透明度出发，中途松开不跳变
            anim->setEndValue(0.7);
            anim->start();
        });

        connect(btn, &QPushButton::released, this, [anim, effect]() {
            anim->stop();
            anim->setStartValue(effect->opacity());
            anim->setEndValue(1.0);
            anim->start();
        });
    }

    // ========== 新增：中间网格左右滑动与回弹初始化 ==========
    m_bounceAnim = new QPropertyAnimation(ui->gridContainer, "pos", this);
    m_bounceAnim->setDuration(350); // 回弹时间 350ms
    m_bounceAnim->setEasingCurve(QEasingCurve::OutCubic); // 带轻微过冲的果冻回弹感（如果不喜欢过冲可改为 QEasingCurve::OutCubic）

    connect(m_bounceAnim, &QPropertyAnimation::finished, this, [this]() {
        ui->gridContainer->move(m_gridOriginPos);
        ui->rowWidget->update();
        ui->contentArea->update();
    });

    // 给中间内容区域及所有子控件（包括网格内的按钮）安装事件过滤器，确保按在图标上也能滑动
    ui->contentArea->installEventFilter(this);
    const auto contentChildren = ui->contentArea->findChildren<QWidget *>();
    for (QWidget *child : contentChildren) {
        child->installEventFilter(this);
    }

    // ========== 新增：后台阻塞接收消息线程 ==========
    m_recvRunning.store(true);
    m_recvThread = QThread::create([this]() {
        extern sqlite3 *db;
        int ret;
        char cjson_str[CJSON_BUF_LEN] = {0}, object_name[CJSON_MEMBER_BUF_LEN] = {0}, action_name[CJSON_MEMBER_BUF_LEN] = {0};
        struct sockaddr_un socket_addr;
        socklen_t socket_addr_len;
        int cjson_param = 0;
        bool cjson_is_ret;

        //如果套接字文件存在，删除套接字文件
        unlink(GUID_CMD_SOCKET_PATHNAME);
        //创建 hubcore socket
        guid_cmd_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
        if (guid_cmd_socket_fd < 0) {
            perror("socket error");
            HubLog(HUB_LOG_ERROR, "creat socket", true, db);
            ret = guid_cmd_socket_fd;
        }
        //初始化信息
        socket_addr.sun_family = AF_UNIX;
        strncpy(socket_addr.sun_path, GUID_CMD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);    //server.socket此时还不存在

        //绑定
        ret = bind(guid_cmd_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，server.socket这个文件就会被创建
        if (ret < 0) {
            perror("bind error");
            HubLog(HUB_LOG_ERROR, "bind socket", true, db);
        }

        while (m_recvRunning.load()) {
            ret = recvfrom(guid_cmd_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
            if(ret <= 0){
                perror("recvfrom error");
                HubLog(HUB_LOG_ERROR, "recvfrom error", true, db);
            }
            else {
                cjson_str[ret] = '\0';
                // qDebug() << "music start CJson_Parse";
                ret = CJson_Parse_Socket(object_name, action_name, &cjson_param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
                }
                else if(strcmp(object_name, CTRLD_LIGHTSTRIP_OBJECT_NAME) == 0 && strcmp(action_name, CTRLD_ACTION_SET_VALUE) == 0){
                    if(cjson_param == '1'){
                        emit LightStripOn(true);
                    }
                    else if(cjson_param == '0'){
                        emit LightStripOn(false);
                    }
                }
                else if(strcmp(object_name, VIDEOD_AUDIO_OBJECT_NAME) == 0){
                    if((cjson_param & VIDEOD_PARAM_MODE_MASK) == VIDEOD_PARAM_PLAY_MODE
                        && ((cjson_param & VIDEOD_PARAM_STATUS_MASK) == VIDEOD_PARAM_START
                            || (cjson_param & VIDEOD_PARAM_STATUS_MASK) == VIDEOD_PARAM_RESUME)){

                        if(last_audio_mode != MUSIC){
                            this->record->exitRecord();
                            this->video->exitVideo();
                            last_audio_mode = MUSIC;
                        }
                        this->music->loadMusicFiles();

                        emit MusicOn(true);
                    }
                    else if((cjson_param & VIDEOD_PARAM_MODE_MASK) == VIDEOD_PARAM_PLAY_MODE
                            && (cjson_param & VIDEOD_PARAM_STATUS_MASK) == VIDEOD_PARAM_PAUSE){
                        emit MusicOn(false);
                    }
                }
            }

            // // 阻塞返回后，先检查是否正在退出
            // if (!m_recvRunning.load()) {
            //     break;
            // }
        }

        ::close(guid_cmd_socket_fd);
    });

    connect(this, &Widget::LightStripOn, this->ctrl, &Ctrl::onLightStripOn);
    connect(this, &Widget::MusicOn, this->music, &Music::onMusicOn);

    connect(m_recvThread, &QThread::finished, m_recvThread, &QObject::deleteLater);
    m_recvThread->start();

    // struct sockaddr_un socket_addr;
    // socket_addr.sun_family = AF_UNIX;
    // strncpy(socket_addr.sun_path, HUBCORE_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);

    // int ret = sendto(guid_socket_fd, GUID_INIT_DONE, strlen(GUID_INIT_DONE)+1, 0, (struct sockaddr *)&socket_addr, sizeof(socket_addr));
    // if(ret < 0){
    //     perror("sendto error");
    //     HubLog(HUB_LOG_ERROR, "sendto error", true, db);
    // }
}

Widget::~Widget()
{
    // 1. 通知循环退出
    m_recvRunning.store(false);
    ::close(guid_cmd_socket_fd);

    if (m_recvThread) {
        if (m_recvThread->isRunning()) {
            m_recvThread->quit();
            m_recvThread->wait();
        }
        m_recvThread = nullptr;
    }

    delete ui;
}

void Widget::applyWallpaper()
{
    const QString wpPath = QStringLiteral(WALLPAPER_PATH);
    if (!QFile::exists(wpPath)) {
        return; // 宏指向的文件尚不存在时，保持 ui 文件里的默认背景
    }

    QImageReader reader(wpPath);
    reader.setAutoTransform(true);
    if (!reader.canRead()) {
        return;
    }

    // 仅替换 QWidget#Widget 的背景图，保留其他控件样式
    const QString cleanUrl = QDir::fromNativeSeparators(wpPath);
    const QString rule = QStringLiteral(
                             "QWidget#Widget { image: url(\"%1\") 0 0 0 0 stretch stretch; }"
                             ).arg(cleanUrl);

    // 若已有旧的动态壁纸样式片段，先移除再追加，避免重复累积
    QString sheet = styleSheet();
    static const QString beginMark = QStringLiteral("/* ===DYNAMIC_WALLPAPER_START=== */");
    static const QString endMark   = QStringLiteral("/* ===DYNAMIC_WALLPAPER_END=== */");

    const int startIdx = sheet.indexOf(beginMark);
    const int endIdx   = sheet.indexOf(endMark);
    if (startIdx != -1 && endIdx != -1 && endIdx >= startIdx) {
        sheet.remove(startIdx, endIdx + endMark.length() - startIdx);
    }

    sheet += QStringLiteral("\n%1\n%2\n%3").arg(beginMark, rule, endMark);
    setStyleSheet(sheet);
}

bool Widget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == ui->contentArea || ui->contentArea->isAncestorOf(qobject_cast<QWidget *>(watched))) {
        switch (event->type()) {
        case QEvent::MouseButtonPress: {
            auto *mouseEvent = static_cast<QMouseEvent *>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                if (m_bounceAnim->state() == QAbstractAnimation::Running) {
                    m_bounceAnim->stop();
                    // 动画被中途打断时，直接归位到真正的基准点，防止基准点漂移
                    if (!m_gridOriginPos.isNull()) {
                        ui->gridContainer->move(m_gridOriginPos);
                    }
                }
                if (!m_isDragging) {
                    m_gridOriginPos = ui->gridContainer->pos();
                }
                m_isPressing = true;
                m_isDragging = false;
                m_pressPos = mouseEvent->globalPosition().toPoint(); // Qt5 改为 mouseEvent->globalPos()
            }
            break;
        }

        case QEvent::MouseMove: {
            if (m_isPressing) {
                auto *mouseEvent = static_cast<QMouseEvent *>(event);
                QPoint currentPos = mouseEvent->globalPosition().toPoint(); // Qt5 改为 mouseEvent->globalPos()
                int dx = currentPos.x() - m_pressPos.x();

                if (!m_isDragging && qAbs(dx) > 10) {
                    m_isDragging = true;

                    if (auto *btn = qobject_cast<QPushButton *>(watched)) {
                        btn->setDown(false);
                        if (auto *eff = qobject_cast<QGraphicsOpacityEffect *>(btn->graphicsEffect())) {
                            eff->setOpacity(1.0);
                        }
                    }
                }

                if (m_isDragging) {
                    const double damping = 0.7;
                    const int maxOffset = 1024;
                    int offset = qBound(-maxOffset, static_cast<int>(dx * damping), maxOffset);

                    ui->gridContainer->move(m_gridOriginPos.x() + offset, m_gridOriginPos.y());
                    ui->rowWidget->update();
                    ui->contentArea->update();
                    return true;
                }
            }
            break;
        }

        case QEvent::MouseButtonRelease: {
            if (m_isPressing) {
                m_isPressing = false;
                if (m_isDragging) {
                    m_isDragging = false;

                    m_bounceAnim->stop();
                    m_bounceAnim->setStartValue(ui->gridContainer->pos());
                    m_bounceAnim->setEndValue(m_gridOriginPos);
                    m_bounceAnim->start();

                    return true;
                }
            }
            break;
        }

        default:
            break;
        }
    }

    return QWidget::eventFilter(watched, event);
}