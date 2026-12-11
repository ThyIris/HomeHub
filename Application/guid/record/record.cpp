// ==================== record.cpp ====================
#include "record.h"
#include "ui_record.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QScroller>
#include <QListWidgetItem>
#include <QIcon>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QCursor>
#include <QDebug>
#include <QGraphicsOpacityEffect>
#include <utility>   // std::as_const

#include "../../common/jsonrpc.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"

static char cjson_str[CJSON_BUF_LEN] = {0}, object_name[CJSON_MEMBER_BUF_LEN] = {0}, action_name[CJSON_MEMBER_BUF_LEN] = {0};
static struct sockaddr_un socket_addr;
static socklen_t socket_addr_len;
static int cjson_param = 0;
static bool cjson_is_ret;

static int ret;
extern int guid_socket_fd;
extern sqlite3 *db;

static void setKeepSpaceVisible(QWidget *w, bool visible)
{
    if (!w) return;
    auto *eff = qobject_cast<QGraphicsOpacityEffect *>(w->graphicsEffect());
    if (!eff) {
        eff = new QGraphicsOpacityEffect(w);
        w->setGraphicsEffect(eff);
    }
    eff->setOpacity(visible ? 1.0 : 0.0);
}

Record::Record(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Record)
{
    ui->setupUi(this);
    connect(ui->progressSlider, &QSlider::sliderReleased, this, &Record::onProgressSliderSliderReleased);

    initRecordDir();

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        if (parent)
            parent->show();
        this->hide();
    });

    // 触屏 / 鼠标拖动滚动
    QScroller::grabGesture(ui->recordList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->recordList->viewport(), QScroller::LeftMouseButtonGesture);

    // 每秒推进录音时长
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &Record::onTimerTimeout);

    // 每秒推进播放进度（与 music.cpp 一致）
    m_playTimer = new QTimer(this);
    m_playTimer->setInterval(1000);
    connect(m_playTimer, &QTimer::timeout, this, &Record::onPlayProgressTimeout);

    connect(ui->startStopBtn,   &QPushButton::toggled, this, &Record::onStartStopToggled);
    connect(ui->pauseResumeBtn, &QPushButton::toggled, this, &Record::onPauseResumeToggled);
    connect(ui->recordList,     &QListWidget::itemClicked, this, &Record::onRecordItemClicked);
    connect(ui->progressSlider, &QSlider::valueChanged, this, [this](int){ updatePlayTimeLabel(); });

    // ---------- 长按删除：定时器（超时临时创建菜单并自动销毁） ----------
    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(300);
    connect(m_longPressTimer, &QTimer::timeout, this, [this](){
        if (!m_pressedItem) return;

        QListWidgetItem *targetItem = m_pressedItem;
        m_pressedItem = nullptr;

        auto *menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setStyleSheet(R"(
            QMenu { background-color: #FFFFFF; border: 2px solid #E4E7EC;
                    border-radius: 16px; padding: 6px; }
            QMenu::item { font-size: 16px; padding: 8px 16px;
                          color: #1E2A38; border-radius: 12px; }
            QMenu::item:selected { background-color: #EBF2FE; color: #1E2A38; }
        )");

        QAction *deleteAction = menu->addAction(QStringLiteral("删除"));
        connect(deleteAction, &QAction::triggered, this, [this, targetItem]() {
            if (!targetItem) return;

            const QString filePath = targetItem->data(Qt::UserRole).toString();
            QFile::remove(filePath);

            const int row = ui->recordList->row(targetItem);
            if (row >= 0) {
                delete ui->recordList->takeItem(row);
            }
        });

        menu->exec(m_pressGlobalPos);
    });

    ui->recordList->viewport()->installEventFilter(this);

    // 默认显示左下角录音时间计数，隐藏播放进度条
    setKeepSpaceVisible(ui->durationLabel, true);
    ui->timeLabel->setVisible(false);
    ui->progressSlider->setVisible(false);
    clearDurationLabel();
    updatePlayTimeLabel();

    // 初次加载列表
    loadRecordFiles();
}

Record::~Record()
{
    if (m_timer) m_timer->stop();
    if (m_playTimer) m_playTimer->stop();
    if (m_longPressTimer) m_longPressTimer->stop();
    delete ui;
}

// ---------------- 目录不存在就创建 ----------------
void Record::initRecordDir()
{
    QDir dir(QString(RECORD_DIR));
    if (!dir.exists()) {
        QDir().mkpath(QString(RECORD_DIR));
    }
}

// ---------------- 扫描目录下录音文件，加入网格列表 ----------------
void Record::loadRecordFiles()
{
    static const QStringList kRecordSuffixes = {
        "wav", "mp3", "m4a", "aac", "amr", "ogg", "flac"
    };

    ui->recordList->clear();

    QDir dir(QString(RECORD_DIR));
    const QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    const QIcon icon(":/pics/Icons/pics/Icons/musicana-organizer-player-256.png");

    for (const QFileInfo &fi : std::as_const(files)) {
        const QString suffix = fi.suffix().toLower();
        if (!kRecordSuffixes.contains(suffix)) continue;

        auto *item = new QListWidgetItem(icon, fi.fileName());
        item->setData(Qt::UserRole, fi.absoluteFilePath());
        item->setTextAlignment(Qt::AlignHCenter | Qt::AlignTop);
        ui->recordList->addItem(item);
    }
}

// ---------------- 每秒 +1 ----------------
void Record::onTimerTimeout()
{
    ++m_durationSec;
    updateDurationLabel();
}

// ---------------- 播放进度每秒 +1 ----------------
void Record::onPlayProgressTimeout()
{
    if (!m_playing || m_playPaused) return;

    const int v = ui->progressSlider->value();
    if (v < ui->progressSlider->maximum()) {
        ui->progressSlider->setValue(v + 1);
        updatePlayTimeLabel();
    }
    if(v+1 >= ui->progressSlider->maximum()){
        m_playTimer->stop();
        m_playPaused = true;
        const bool blocked = ui->pauseResumeBtn->blockSignals(true);
        ui->pauseResumeBtn->setChecked(true);
        ui->pauseResumeBtn->setEnabled(false);
        ui->pauseResumeBtn->blockSignals(blocked);
    }
}

// ---------------- 开始 / 停止录音 ----------------
void Record::onStartStopToggled(bool checked)
{
    m_recording = checked;

    if (m_recording) {
        // 开始录音时自动停止播放，切回左下角时间计数并隐藏进度条
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        m_playTimer->stop();
        m_playing = false;
        m_playPaused = false;
        m_currentPlayPath.clear();
        ui->progressSlider->setValue(0);
        updatePlayTimeLabel();
        ui->timeLabel->setVisible(false);
        ui->progressSlider->setVisible(false);
        setKeepSpaceVisible(ui->durationLabel, true);
        // 阻塞屏蔽信号，防止触发toggle事件
        const bool blocked = ui->pauseResumeBtn->blockSignals(true);
        ui->pauseResumeBtn->setEnabled(true);
        ui->pauseResumeBtn->setChecked(false);
        ui->pauseResumeBtn->blockSignals(blocked);

        m_paused = false;
        clearDurationLabel();

        const QString ts = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
        const QString fullPath = QDir(QString::fromUtf8(VIDEOD_AUDIO_ACTION_REC_PATH))
                                     .filePath(ts + QStringLiteral(".wav"));

        // 必须用具名 QByteArray 变量保存生命周期，直到 C 接口调用结束
        const QByteArray pathBytes = fullPath.toLocal8Bit(); // 若文件系统/路径用 UTF-8，可改用 toUtf8()
        const char *cPath = pathBytes.constData();

        // TODO: 在此处加入正式开始录音逻辑
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, (char *)cPath,
                               VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_START,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        m_timer->start();
    } else {
        m_timer->stop();
        const bool blocked = ui->pauseResumeBtn->blockSignals(true);
        ui->pauseResumeBtn->setEnabled(false);
        ui->pauseResumeBtn->setChecked(true);
        ui->pauseResumeBtn->blockSignals(blocked);
        clearDurationLabel();
        m_paused = false;
        // TODO: 在此处加入正式停止录音逻辑
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        QTimer::singleShot(200, this, [this]() {
            loadRecordFiles();
        });
    }
}

// ---------------- 暂停 / 恢复（录音与播放统一在 toggle 处理） ----------------
void Record::onPauseResumeToggled(bool checked)
{
    if (m_recording) {
        m_paused = checked;
        if (m_paused) {
            // TODO: 在此处加入正式暂停录音逻辑
            ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                                   VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_PAUSE,
                                   false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
            }
            m_timer->stop();
        } else {
            // TODO: 在此处加入正式恢复录音逻辑
            ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                                   VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_RESUME,
                                   false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
            }
            m_timer->start();
        }
        return;
    }

    else if (m_playing) {
        m_playPaused = checked;
        if (m_playPaused) {
            // TODO: 在此处加入正式暂停播放逻辑
            ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                                   VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_PAUSE,
                                   false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
            }
            m_playTimer->stop();
        } else {
            // TODO: 在此处加入正式恢复/开始播放逻辑（m_currentPlayPath）
            ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                                   VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_RESUME,
                                   false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
                HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
            }
            if (ui->progressSlider->value() >= ui->progressSlider->maximum()) {
                ui->progressSlider->setValue(0);
                updatePlayTimeLabel();
                const bool blocked = ui->pauseResumeBtn->blockSignals(true);
                ui->pauseResumeBtn->setChecked(true);
                ui->pauseResumeBtn->setEnabled(false);
                ui->pauseResumeBtn->blockSignals(blocked);
            }
            m_playTimer->start();
        }
    }
}

// ---------------- 点击录音项：触发播放 toggle（自动停止录音） ----------------
void Record::onRecordItemClicked(QListWidgetItem *item)
{
    if (!item) return;

    m_currentPlayPath = item->data(Qt::UserRole).toString();
    if (m_currentPlayPath.isEmpty()) return;

    // 若正在录音，先停止录音
    if (m_recording || ui->startStopBtn->isChecked()) {
        const bool blocked = ui->startStopBtn->blockSignals(true);
        ui->startStopBtn->setChecked(false);
        ui->startStopBtn->blockSignals(blocked);
        m_recording = false;
        // TODO：停止录音
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
        QTimer::singleShot(200, this, [this]() {
            loadRecordFiles();

        });
    }

    // 切到播放界面状态：隐藏左下角录音时长，显示进度条
    m_playing = true;
    m_playPaused = false;
    setKeepSpaceVisible(ui->durationLabel, false);
    ui->timeLabel->setVisible(true);
    ui->progressSlider->setVisible(true);
    ui->progressSlider->setValue(0);
    updatePlayTimeLabel();

    const bool blocked = ui->pauseResumeBtn->blockSignals(true);
    ui->pauseResumeBtn->setEnabled(true);
    ui->pauseResumeBtn->setChecked(false);
    ui->pauseResumeBtn->blockSignals(blocked);

    // 首次点击列表项时直接启动进度推进（后续由 pauseResumeBtn toggle 控制暂停/继续）

    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "epoll_create", true, db);
        ret = epoll_fd;
        return;
    }

    event.events = EPOLLIN;
    event.data.fd = guid_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, guid_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        return;
    }

    QByteArray pathBytes = m_currentPlayPath.toUtf8(); // 路径含本地编码也可用 toLocal8Bit()
    const char *cPath = pathBytes.constData();

    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, (char *)cPath,
                           VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_START,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }

    nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 1000);
    if(nfds <= 0 || !(events[0].events & EPOLLIN) || guid_socket_fd != events[0].data.fd){
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_STOP,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
        return;
    }

    ret = recvfrom(guid_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
    if(ret <= 0){
        perror("recvfrom error");
        HubLog(HUB_LOG_ERROR, "recvfrom error", true, db);
    }
    else {
        cjson_str[ret] = '\0';

        ret = CJson_Parse_Socket(object_name, action_name, &cjson_param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
        if(ret < 0){
            HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
        }
        else if(strcmp(object_name, VIDEOD_AUDIO_OBJECT_NAME) == 0 && strcmp(action_name, VIDEOD_AUDIO_ACTION_GET_TIME) == 0){
            if(cjson_param >= 0){
                ui->progressSlider->setMaximum(cjson_param);
                updatePlayTimeLabel();
                m_playTimer->start();
            }
        }
    }
}

// ---------------- 更新时长标签 ----------------
void Record::updateDurationLabel()
{
    ui->durationLabel->setText(formatTime(m_durationSec));
}

void Record::clearDurationLabel()
{
    m_durationSec = 0;
    ui->durationLabel->setText(formatTime(0));
}

void Record::updatePlayTimeLabel()
{
    ui->timeLabel->setText(
        QStringLiteral("%1 / %2")
            .arg(formatPlayTime(ui->progressSlider->value()))
            .arg(formatPlayTime(ui->progressSlider->maximum())));
}

QString Record::formatTime(int seconds) const
{
    if (seconds < 0) seconds = 0;
    const int h = seconds / 3600;
    const int m = (seconds % 3600) / 60;
    const int s = seconds % 60;
    return QString("%1:%2:%3")
        .arg(h)
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

QString Record::formatPlayTime(int seconds) const
{
    if (seconds < 0) seconds = 0;
    const int m = seconds / 60;
    const int s = seconds % 60;
    return QString("%1:%2")
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

// ---------------- 事件过滤：长按列表项弹删除菜单 ----------------
bool Record::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->recordList->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_pressedItem = ui->recordList->itemAt(me->position().toPoint());
                if (m_pressedItem) {
                    m_pressGlobalPos = me->globalPosition().toPoint();
                    m_longPressTimer->start();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            if (m_longPressTimer->isActive()) {
                m_longPressTimer->stop();
                m_pressedItem = nullptr;
            }
        }
    }

    return QDialog::eventFilter(obj, event);
}

void Record::onProgressSliderSliderReleased()
{
    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, VIDEOD_AUDIO_ACTION_SET_TIME,
                           ui->progressSlider->value(),
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Record::exitRecord(){
    m_playing = false;
    m_recording = false;
    m_playPaused = false;
    m_paused = false;
    m_playTimer->stop();
    ui->progressSlider->setValue(0);
    updatePlayTimeLabel();
    clearDurationLabel();
    bool blocked = ui->pauseResumeBtn->blockSignals(true);
    ui->pauseResumeBtn->setChecked(true);
    ui->pauseResumeBtn->setEnabled(false);
    ui->pauseResumeBtn->blockSignals(blocked);

    blocked = ui->startStopBtn->blockSignals(true);
    ui->startStopBtn->setChecked(false);
    ui->startStopBtn->blockSignals(blocked);



    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                           VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_STOP,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }

    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                           VIDEOD_PARAM_RECORD_MODE | VIDEOD_PARAM_STOP,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}