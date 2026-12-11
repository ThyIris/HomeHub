// ==================== music.cpp ====================
#include "music.h"
#include "ui_music.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QScroller>
#include <QListWidgetItem>
#include <QIcon>
#include <QDebug>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QCursor>
#include <utility>   // std::as_const

#include "../../common/hub.h"
#include "../../common/hub_log.h"
#include "../../common/jsonrpc.h"

static char cjson_str[CJSON_BUF_LEN] = {0}, object_name[CJSON_MEMBER_BUF_LEN] = {0}, action_name[CJSON_MEMBER_BUF_LEN] = {0};
static struct sockaddr_un socket_addr;
static socklen_t socket_addr_len;
static int cjson_param = 0;
static bool cjson_is_ret;

static int ret;
extern int guid_socket_fd;
extern sqlite3 *db;

static bool Start_NewMusic(QString m_currentMusicPath){
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "epoll_create", true, db);
        ret = epoll_fd;
        return false;
    }

    event.events = EPOLLIN;
    event.data.fd = guid_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, guid_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        return false;
    }

    QByteArray pathBytes = m_currentMusicPath.toUtf8(); // 路径含本地编码也可用 toLocal8Bit()
    const char *cPath = pathBytes.constData();

    // qDebug() << "music start socketsend";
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
        return false;
    }

    // qDebug() << "music start recvfrom";
    ret = recvfrom(guid_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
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
        else if(strcmp(object_name, VIDEOD_AUDIO_OBJECT_NAME) == 0 && strcmp(action_name, VIDEOD_AUDIO_ACTION_GET_TIME) == 0){
            if(cjson_param >= 0){
                // qDebug() << "music start ok";
                return true;
            }
        }
    }

    // qDebug() << "music start failed";
    return false;
}

Music::Music(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Music)
{
    ui->setupUi(this);
    connect(ui->progressSlider, &QSlider::sliderReleased, this, &Music::onProgressSliderSliderReleased);

    initMusicDir();

    // 触屏/鼠标拖动滚动
    QScroller::grabGesture(ui->musicList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->musicList->viewport(), QScroller::LeftMouseButtonGesture);

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        if (parent)
            parent->show();
        this->hide();
    });

    // 每秒进度 +1
    m_progressTimer = new QTimer(this);
    m_progressTimer->setInterval(1000);
    connect(m_progressTimer, &QTimer::timeout, this, &Music::onProgressTimeout);

    // 上一首 / 下一首 / 播放暂停 / 点击列表项播放
    connect(ui->prevBtn,      &QPushButton::clicked,     this, &Music::onPrevClicked);
    connect(ui->nextBtn,      &QPushButton::clicked,     this, &Music::onNextClicked);
    connect(ui->playPauseBtn, &QPushButton::toggled,     this, &Music::onPlayPauseToggled);
    connect(ui->musicList,    &QListWidget::itemClicked, this, &Music::onMusicItemClicked);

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

            const int row = ui->musicList->row(targetItem);
            if (row >= 0) {
                delete ui->musicList->takeItem(row);
            }
        });

        menu->exec(m_pressGlobalPos);
    });

    connect(ui->progressSlider, &QSlider::valueChanged, this, [this](int){ updatePlayTimeLabel(); });

    ui->musicList->viewport()->installEventFilter(this);

    ui->progressSlider->setValue(0);
    updatePlayTimeLabel();

    // 加载
    loadMusicFiles();
}

Music::~Music()
{
    if (m_progressTimer) m_progressTimer->stop();
    if (m_longPressTimer) m_longPressTimer->stop();
    delete ui;
}

// ---------------- 目录不存在就创建 ----------------
void Music::initMusicDir()
{
    QDir dir(QString(MUSIC_DIR));
    if (!dir.exists()) {
        QDir().mkpath(QString(MUSIC_DIR));
    }
}

// ---------------- 扫描目录下音乐文件，加入网格列表 ----------------
void Music::loadMusicFiles()
{
    static const QStringList kMusicSuffixes = {
        "mp3", "wav", "flac", "ogg", "m4a", "aac", "wma", "ape"
    };

    ui->musicList->clear();

    QDir dir(QString(MUSIC_DIR));
    const QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    const QIcon icon(":/pics/Icons/pics/Icons/tomplay-sheet-music-256.png");

    for (const QFileInfo &fi : std::as_const(files)) {
        const QString suffix = fi.suffix().toLower();
        if (!kMusicSuffixes.contains(suffix))
            continue;

        auto *item = new QListWidgetItem(icon, fi.fileName());
        item->setData(Qt::UserRole, fi.absoluteFilePath());
        item->setTextAlignment(Qt::AlignHCenter | Qt::AlignTop);
        ui->musicList->addItem(item);
    }
    showItemSelect();
}

// ---------------- 进度条与时间标签每秒 +1 ----------------
void Music::onProgressTimeout()
{
    if (!m_playing) return;

    const int v = ui->progressSlider->value();
    if (v < ui->progressSlider->maximum()) {
        ui->progressSlider->setValue(v + 1);
        updatePlayTimeLabel();
    }
    if(v+1 >= ui->progressSlider->maximum()) {
        m_progressTimer->stop();
        ui->nextBtn->click();
        ui->progressSlider->setValue(0);
        updatePlayTimeLabel();
    }
}

// ---------------- 点击音乐项：播放并输出文件路径 ----------------
void Music::onMusicItemClicked(QListWidgetItem *item)
{
    if (!item) return;

    const QString filePath = item->data(Qt::UserRole).toString();
    if (filePath.isEmpty()) return;

    m_currentMusicPath = filePath;
    m_playing = true;
    ui->progressSlider->setValue(0);

    if(Start_NewMusic(m_currentMusicPath)){
        ui->progressSlider->setMaximum(cjson_param);
        updatePlayTimeLabel();
        const bool blocked = ui->playPauseBtn->blockSignals(true);
        ui->playPauseBtn->setChecked(true);
        ui->playPauseBtn->blockSignals(blocked);
        m_progressTimer->start();
    }
    // updatePlayTimeLabel();
    // ui->playPauseBtn->setChecked(true);
    // m_progressTimer->start();

    // qDebug() << "播放音乐:" << m_currentMusicPath;

}

// ---------------- 播放 / 暂停切换（暂停时不更新进度） ----------------
void Music::onPlayPauseToggled(bool checked)
{
    // checked == true 表示播放，checked == false 表示暂停
    if (checked) {
        if (m_currentMusicPath.isEmpty() && ui->musicList->count() > 0) {
            int row = ui->musicList->currentRow();
            if (row < 0)
                row = 0;
            auto *item = ui->musicList->item(row);
            if (item) {
                ui->musicList->setCurrentItem(item);
                m_currentMusicPath = item->data(Qt::UserRole).toString();
                // qDebug() << "播放音乐:" << m_currentMusicPath;
                if(Start_NewMusic(m_currentMusicPath)){
                    ui->progressSlider->setMaximum(cjson_param);
                    updatePlayTimeLabel();
                    const bool blocked = ui->playPauseBtn->blockSignals(true);
                    ui->playPauseBtn->setChecked(true);
                    ui->playPauseBtn->blockSignals(blocked);
                    m_playing = true;
                    m_progressTimer->start();
                }
                return;
            }
        }
        else if(!m_currentMusicPath.isEmpty() && replay){
            replay = false;
            if(Start_NewMusic(m_currentMusicPath)){
                ui->progressSlider->setMaximum(cjson_param);
                updatePlayTimeLabel();
                const bool blocked = ui->playPauseBtn->blockSignals(true);
                ui->playPauseBtn->setChecked(true);
                ui->playPauseBtn->blockSignals(blocked);
                m_progressTimer->start();
            }
        }

        // if (ui->progressSlider->value() >= ui->progressSlider->maximum()) {
        //     ui->progressSlider->setValue(0);
        //     updatePlayTimeLabel();
        // }

        // TODO:播放
        // qDebug() << "播放";
        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_RESUME,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        m_progressTimer->start();
        m_playing = true;
    } else {
        // TODO:暂停
        // qDebug() << "暂停";

        ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                               VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_PAUSE,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        m_playing = false;
        m_progressTimer->stop();
        updatePlayTimeLabel();
    }
}

QString Music::formatPlayTime(int seconds) const
{
    if (seconds < 0) seconds = 0;
    const int m = seconds / 60;
    const int s = seconds % 60;
    return QString("%1:%2")
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

void Music::updatePlayTimeLabel()
{
    ui->timeLabel->setText(
        QStringLiteral("%1 / %2")
            .arg(formatPlayTime(ui->progressSlider->value()))
            .arg(formatPlayTime(ui->progressSlider->maximum())));
}

// ---------------- 上一首：选中上一首、更新路径与进度条 ----------------
void Music::onPrevClicked()
{
    if (ui->musicList->count() == 0)
        return;

    int row = ui->musicList->currentRow() - 1;
    if (row < 0)
        row = ui->musicList->count() - 1;

    auto *item = ui->musicList->item(row);
    if (!item)
        return;

    ui->musicList->clearSelection();
    ui->musicList->setCurrentItem(item);
    item->setSelected(true);

    m_currentMusicPath = item->data(Qt::UserRole).toString();
    m_playing = true;
    ui->progressSlider->setValue(0);

    if(Start_NewMusic(m_currentMusicPath)){
        ui->progressSlider->setMaximum(cjson_param);
        updatePlayTimeLabel();
        const bool blocked = ui->playPauseBtn->blockSignals(true);
        ui->playPauseBtn->setChecked(true);
        ui->playPauseBtn->blockSignals(blocked);
        m_progressTimer->start();
    }
}

// ---------------- 下一首：选中下一首、更新路径与进度条 ----------------
void Music::onNextClicked()
{
    if (ui->musicList->count() == 0)
        return;

    int row = ui->musicList->currentRow() + 1;
    if (row >= ui->musicList->count())
        row = 0;

    auto *item = ui->musicList->item(row);
    if (!item)
        return;

    ui->musicList->clearSelection();
    ui->musicList->setCurrentItem(item);
    item->setSelected(true);

    m_currentMusicPath = item->data(Qt::UserRole).toString();
    m_playing = true;
    ui->progressSlider->setValue(0);

    if(Start_NewMusic(m_currentMusicPath)){
        ui->progressSlider->setMaximum(cjson_param);
        updatePlayTimeLabel();
        const bool blocked = ui->playPauseBtn->blockSignals(true);
        ui->playPauseBtn->setChecked(true);
        ui->playPauseBtn->blockSignals(blocked);
        m_progressTimer->start();
    }
}

// ---------------- 事件过滤：长按列表项弹删除菜单 ----------------
bool Music::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->musicList->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_pressedItem = ui->musicList->itemAt(me->position().toPoint());
                if (m_pressedItem) {
                    m_pressGlobalPos = me->globalPosition().toPoint();
                    m_longPressTimer->start();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            // 没触发长按（快速点击）→ 停定时器清状态，让 itemClicked 正常发出
            if (m_longPressTimer->isActive()) {
                m_longPressTimer->stop();
                m_pressedItem = nullptr;
            }
        }
    }

    return QDialog::eventFilter(obj, event);
}

void Music::showItemSelect()
{
    if (ui->musicList->count() == 0) {
        return;
    }

    int row = ui->musicList->currentRow();
    QListWidgetItem *item = (row >= 0) ? ui->musicList->item(row) : nullptr;

    // 兜底 1：按当前正在播放的路径匹配 item
    if (!item && !m_currentMusicPath.isEmpty()) {
        for (int i = 0; i < ui->musicList->count(); ++i) {
            QListWidgetItem *candidate = ui->musicList->item(i);
            if (candidate && candidate->data(Qt::UserRole).toString() == m_currentMusicPath) {
                item = candidate;
                row = i;
                break;
            }
        }
    }

    // 兜底 2：默认选中第 0 项
    if (!item) {
        row = 0;
        item = ui->musicList->item(row);
    }

    if (!item) {
        qDebug() << "no item";
        return;
    }

    ui->musicList->setCurrentRow(row);
    item->setSelected(true);
    ui->musicList->scrollToItem(item);
}

void Music::onProgressSliderSliderReleased()
{
    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, VIDEOD_AUDIO_ACTION_SET_TIME,
                           ui->progressSlider->value(),
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Music::exitMusic(){
    m_progressTimer->stop();
    m_playing = false;
    replay = true;
    ui->progressSlider->setValue(0);
    updatePlayTimeLabel();
    const bool blocked = ui->playPauseBtn->blockSignals(true);
    ui->playPauseBtn->setChecked(false);
    ui->playPauseBtn->blockSignals(blocked);

    ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "",
                           VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_STOP,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Music::onMusicOn(bool on){
    ui->playPauseBtn->setChecked(on);
}