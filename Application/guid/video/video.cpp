#include "video.h"
#include "ui_video.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QScroller>
#include <QListWidgetItem>
#include <QIcon>
#include <QDebug>
#include <QSet>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QScrollerProperties>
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

static const char *kDefaultThumbIcon = ":/pics/Icons/pics/Icons/novavideo-video-editor-maker-256.png";

static bool Start_NewVideo(QString m_currentVideoPath){
    QByteArray pathBytes = m_currentVideoPath.toUtf8(); // 路径含本地编码也可用 toLocal8Bit()
    const char *cPath = pathBytes.constData();

    ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, (char *)cPath,
                           VIDEOD_PARAM_START,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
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
        else if(strcmp(object_name, VIDEOD_VIDEO_OBJECT_NAME) == 0 && strcmp(action_name, VIDEOD_VIDEO_ACTION_GET_TIME) == 0){
            if(cjson_param >= 0){
                return true;
            }
        }
    }

    return false;
}

Video::Video(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Video)
{
    setAttribute(Qt::WA_TranslucentBackground);
    ui->setupUi(this);
    connect(ui->progressSlider, &QSlider::sliderReleased, this, &Video::onProgressSliderSliderReleased);

    initDir();

    QScroller::grabGesture(ui->videoList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->videoList->viewport(), QScroller::LeftMouseButtonGesture);

    {
        QScroller *scroller = QScroller::scroller(ui->videoList->viewport());
        QScrollerProperties props = scroller->scrollerProperties();
        props.setScrollMetric(QScrollerProperties::MousePressEventDelay, 0.1);
        scroller->setScrollerProperties(props);
    }

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        ui->playBtn->setChecked(false);
        if (parent) parent->show();
        hide();
    });

    connect(ui->videoList, &QListWidget::itemClicked,
            this, &Video::onItemClicked);
    connect(ui->playBtn, &QPushButton::toggled, this, &Video::onPlayToggled);
    connect(ui->prevBtn, &QPushButton::clicked, this, &Video::onPrevClicked);
    connect(ui->nextBtn, &QPushButton::clicked, this, &Video::onNextClicked);

    m_progressTimer = new QTimer(this);
    m_progressTimer->setInterval(1000);
    connect(m_progressTimer, &QTimer::timeout, this, &Video::onTimerTimeout);

    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(300);
    connect(m_longPressTimer, &QTimer::timeout,
            this, &Video::onLongPressTimeout);
    connect(ui->progressSlider, &QSlider::valueChanged, this, [this](int value){
        ui->progressSlider->setValue(value);
        updateTimeLabel();
    });

    ui->videoList->viewport()->installEventFilter(this);

    // 初始化时间显示
    ui->progressSlider->setValue(0);
    updateTimeLabel();

    refresh();

    video_window = new QDialog(this);
    video_window->setAttribute(Qt::WA_TranslucentBackground);
    video_window->setGeometry(VIDEO_WIN_X, VIDEO_WIN_Y, VIDEO_WIN_W, VIDEO_WIN_H);
    video_window->raise();
}

Video::~Video()
{
    if (m_progressTimer)  m_progressTimer->stop();
    if (m_longPressTimer) m_longPressTimer->stop();
    delete ui;
}

void Video::initDir()
{
    QDir dir(QString(VIDEO_DIR));
    if (!dir.exists()) QDir().mkpath(QString(VIDEO_DIR));

    QDir thumbDir(QString(VIDEO_DIR) + "/" + QString(VIDEO_THUMB_SUBDIR));
    if (!thumbDir.exists()) QDir().mkpath(thumbDir.absolutePath());
}

QString Video::findThumb(const QString &videoPath) const
{
    static const QStringList kThumbSuffixes = {
        "jpg", "jpeg", "png", "bmp", "webp"
    };

    QFileInfo vfi(videoPath);
    const QString baseName = vfi.completeBaseName();

    QDir thumbDir(QString(VIDEO_DIR) + "/" + QString(VIDEO_THUMB_SUBDIR));
    if (!thumbDir.exists()) return QString();

    for (const QString &suf : kThumbSuffixes) {
        const QString candidate = thumbDir.absoluteFilePath(baseName + "." + suf);
        if (QFile::exists(candidate)) return candidate;
    }
    return QString();
}

void Video::refresh()
{
    static const QStringList kVideoSuffixes = {
        "mp4", "mkv", "avi", "mov", "webm", "flv", "wmv", "m4v", "3gp", "ts"
    };
    static const int kHasCustomThumbRole = Qt::UserRole + 1;

    QDir dir(QString(VIDEO_DIR));
    if (!dir.exists()) return;

    const QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    QSet<QString> diskPaths;
    for (const QFileInfo &fi : std::as_const(files)) {
        if (!kVideoSuffixes.contains(fi.suffix().toLower())) continue;
        diskPaths.insert(fi.absoluteFilePath());
    }

    for (int i = ui->videoList->count() - 1; i >= 0; --i) {
        QListWidgetItem *item = ui->videoList->item(i);
        if (!diskPaths.contains(item->data(Qt::UserRole).toString()))
            delete ui->videoList->takeItem(i);
    }

    m_videoPaths.clear();
    QSet<QString> existing;
    for (int i = 0; i < ui->videoList->count(); ++i) {
        QListWidgetItem *item = ui->videoList->item(i);
        const QString p = item->data(Qt::UserRole).toString();
        m_videoPaths.append(p);
        existing.insert(p);

        // 对已存在的视频项：若尚未设置封面，重新检查封面目录
        if (!item->data(kHasCustomThumbRole).toBool()) {
            const QString thumb = findThumb(p);
            if (!thumb.isEmpty()) {
                item->setIcon(QIcon(thumb));
                item->setData(kHasCustomThumbRole, true);
            }
        }
    }

    for (const QFileInfo &fi : std::as_const(files)) {
        if (!kVideoSuffixes.contains(fi.suffix().toLower())) continue;

        const QString absPath = fi.absoluteFilePath();
        if (existing.contains(absPath)) continue;

        const QString thumb = findThumb(absPath);
        const bool hasThumb = !thumb.isEmpty();
        const QIcon icon = hasThumb
                               ? QIcon(thumb)
                               : QIcon(kDefaultThumbIcon);

        auto *item = new QListWidgetItem(icon, fi.completeBaseName());
        item->setData(Qt::UserRole, absPath);
        item->setData(kHasCustomThumbRole, hasThumb);
        ui->videoList->addItem(item);
        m_videoPaths.append(absPath);
    }
}

void Video::onItemClicked(QListWidgetItem *item)
{
    // qDebug()<<ui->videoArea->x();
    // qDebug()<<ui->videoArea->y();
    // qDebug()<<ui->videoArea->width();
    // qDebug()<<ui->videoArea->height();

    if (!item) return;
    // qDebug() << "选择视频:" << item->data(Qt::UserRole).toString();

    // 初始化时间显示
    m_progressTimer->stop();
    ui->progressSlider->setValue(0);
    if(Start_NewVideo(item->data(Qt::UserRole).toString())){
        ui->progressSlider->setMaximum(cjson_param);
        updateTimeLabel();
        const bool blocked = ui->playBtn->blockSignals(true);
        ui->playBtn->setChecked(true);
        ui->playBtn->blockSignals(blocked);
        m_progressTimer->start();
    }
}

// ---------------- 播放 / 暂停 ----------------
void Video::onPlayToggled(bool checked)
{
    if (checked) {
        // 没选中任何项 → 默认选第一项作为当前播放
        if (ui->videoList->currentRow() < 0 && !m_videoPaths.isEmpty()) {
            ui->videoList->setCurrentRow(0);
            QListWidgetItem *item = ui->videoList->currentItem();
            if(Start_NewVideo(item->data(Qt::UserRole).toString())){
                ui->progressSlider->setMaximum(cjson_param);
                updateTimeLabel();
                const bool blocked = ui->playBtn->blockSignals(true);
                ui->playBtn->setChecked(true);
                ui->playBtn->blockSignals(blocked);
                m_progressTimer->start();
                return;
            }
        }
        if (ui->videoList->currentRow() >= 0 && !m_videoPaths.isEmpty() && replay) {
            replay = false;
            QListWidgetItem *item = ui->videoList->currentItem();
            if(Start_NewVideo(item->data(Qt::UserRole).toString())){
                ui->progressSlider->setMaximum(cjson_param);
                updateTimeLabel();
                const bool blocked = ui->playBtn->blockSignals(true);
                ui->playBtn->setChecked(true);
                ui->playBtn->blockSignals(blocked);
                m_progressTimer->start();
                return;
            }
        }

        // TODO：播放
        // qDebug() << "开始播放:" << m_videoPaths.value(ui->videoList->currentRow());
        ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, "",
                               VIDEOD_PARAM_RESUME,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
        m_progressTimer->start();
    } else {
        // TODO：暂停
        // qDebug() << "暂停";
        ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, "",
                               VIDEOD_PARAM_PAUSE,
                               false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
        m_progressTimer->stop();
    }
}

// ---------------- 上一部 ----------------
void Video::onPrevClicked()
{
    if (m_videoPaths.isEmpty()) return;

    int row = ui->videoList->currentRow();
    if (row < 0) row = 0;              // 没选中就从第 0 项开始算
    row = (row - 1 + m_videoPaths.count()) % m_videoPaths.count();

    ui->videoList->setCurrentRow(row);          // 更新选中项
    ui->videoList->scrollToItem(ui->videoList->item(row),
                                QAbstractItemView::PositionAtCenter);

    // 初始化时间显示
    m_progressTimer->stop();
    ui->progressSlider->setValue(0);
    QListWidgetItem *item = ui->videoList->currentItem();
    if(Start_NewVideo(item->data(Qt::UserRole).toString())){
        ui->progressSlider->setMaximum(cjson_param);
        updateTimeLabel();
        const bool blocked = ui->playBtn->blockSignals(true);
        ui->playBtn->setChecked(true);
        ui->playBtn->blockSignals(blocked);
        m_progressTimer->start();
    }

    // qDebug() << "上一部:" << m_videoPaths.value(row);
    // m_progressTimer->start();
}

// ---------------- 下一部 ----------------
void Video::onNextClicked()
{
    if (m_videoPaths.isEmpty()) return;

    int row = ui->videoList->currentRow();
    if (row < 0) row = -1;             // 没选中就从 -1 开始算，+1 后落到 0
    row = (row + 1) % m_videoPaths.count();

    ui->videoList->setCurrentRow(row);
    ui->videoList->scrollToItem(ui->videoList->item(row),
                                QAbstractItemView::PositionAtCenter);

    // 初始化时间显示
    m_progressTimer->stop();
    ui->progressSlider->setValue(0);
    QListWidgetItem *item = ui->videoList->currentItem();
    if(Start_NewVideo(item->data(Qt::UserRole).toString())){
        ui->progressSlider->setMaximum(cjson_param);
        updateTimeLabel();
        const bool blocked = ui->playBtn->blockSignals(true);
        ui->playBtn->setChecked(true);
        ui->playBtn->blockSignals(blocked);
        m_progressTimer->start();
    }

    // qDebug() << "下一部:" << m_videoPaths.value(row);
    // m_progressTimer->start();
}

// ---------------- 每秒进度 +1 并刷新时间 ----------------
void Video::onTimerTimeout()
{
    const int v = ui->progressSlider->value();

    if (v < ui->progressSlider->maximum()) {
        ui->progressSlider->setValue(v + 1);
        updateTimeLabel();
    }
    if(v+1 >= ui->progressSlider->maximum()){
        m_progressTimer->stop();
        ui->nextBtn->click();
    }
}

// ---------------- 时间格式化 ----------------
QString Video::formatTime(int seconds) const
{
    if (seconds < 0) seconds = 0;
    const int h = seconds / 3600;
    const int m = (seconds % 3600) / 60;
    const int s = seconds % 60;
    return QString("%1:%2:%3")
        .arg(h, 2, 10, QChar('0'))
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

void Video::updateTimeLabel()
{
    ui->timeLabel->setText(
        QStringLiteral("%1 / %2")
            .arg(formatTime(ui->progressSlider->value()))
            .arg(formatTime(ui->progressSlider->maximum())));
}

// ---------------- 长按 → 删除菜单 ----------------
void Video::onLongPressTimeout()
{
    if (!m_pressedItem) return;

    QListWidgetItem *targetItem = m_pressedItem;
    m_pressedItem = nullptr;

    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setStyleSheet(R"(
        QMenu { background-color: #FFFFFF; border: 2px solid #E4E7EC;
                border-radius: 16px; padding: 8px; }
        QMenu::item { font-size: 16px; padding: 12px 16px;
                      color: #1E2A38; border-radius: 12px; }
        QMenu::item:selected { background-color: #EBF2FE; color: #1E2A38; }
    )");

    QAction *deleteAction = menu->addAction(QStringLiteral("删除"));
    connect(deleteAction, &QAction::triggered, this, [this, targetItem]() {
        if (!targetItem) return;
        const int index = ui->videoList->row(targetItem);
        deleteAt(index);
    });

    menu->exec(m_pressGlobalPos);
}

void Video::deleteAt(int index)
{
    if (index < 0 || index >= m_videoPaths.count()) return;

    const QString filePath = m_videoPaths.at(index);
    const QString thumb = findThumb(filePath);
    if (!thumb.isEmpty()) QFile::remove(thumb);

    QFile::remove(filePath);

    m_videoPaths.removeAt(index);
    delete ui->videoList->takeItem(index);
}

bool Video::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->videoList->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_pressedItem = ui->videoList->itemAt(me->position().toPoint());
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
void Video::onProgressSliderSliderReleased()
{
    ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, VIDEOD_VIDEO_ACTION_SET_TIME,
                           ui->progressSlider->value(),
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Video::exitVideo(){
    m_progressTimer->stop();
    ui->progressSlider->setValue(0);
    updateTimeLabel();
    replay = true;
    const bool blocked = ui->playBtn->blockSignals(true);
    ui->playBtn->setChecked(false);
    ui->playBtn->blockSignals(blocked);

    ret = CJson_SocketSend(VIDEOD_VIDEO_OBJECT_NAME, "",
                           VIDEOD_PARAM_STOP,
                           false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}
