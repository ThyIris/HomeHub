// ==================== album.cpp ====================
#include "album.h"
#include "ui_album.h"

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
#include <QPainter>
#include <QPropertyAnimation>
#include <QImageReader>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QSet>
#include <utility>   // std::as_const

#include "../../common/hub.h"

Album::Album(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Album)
{
    ui->setupUi(this);

    initDir();

    QScroller::grabGesture(ui->thumbList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->thumbList->viewport(), QScroller::LeftMouseButtonGesture);

    // ---- 新增：缩短 QScroller 的按下事件延迟 ----
    QScroller *scroller = QScroller::scroller(ui->thumbList->viewport());
    QScrollerProperties props = scroller->scrollerProperties();

    // 默认通常是 0.25 秒，改成 0.1 秒或更小可以明显改善手感
    // 注意：这个值不能设置得太小，否则可能影响滑动的识别
    props.setScrollMetric(QScrollerProperties::MousePressEventDelay, 0.05);

    // 可选：同时减小拖动开始距离，让滑动更快被识别，间接减少等待感
    // 默认值约为 5mm 对应的像素值
    props.setScrollMetric(QScrollerProperties::DragStartDistance, 0.005);

    scroller->setScrollerProperties(props);

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        if(BackToCamera){
            emit backToShowCamera();
        }
        else{
            if (parent)
                parent->show();
            hide();
        }
    });

    connect(ui->thumbList, &QListWidget::itemClicked,
            this, &Album::onThumbClicked);

    // 全屏层
    m_overlay       = ui->fullscreenOverlay;
    m_fullImage     = ui->fullImage;
    m_fullImageNext = ui->fullImageNext;
    m_fullBackBtn   = ui->fullBackBtn;
    m_fullDelBtn    = ui->fullDelBtn;

    m_overlay->setGeometry(0, 0, width(), height());
    m_fullImage->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_fullImageNext->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_fullImageNext->hide();
    m_overlay->installEventFilter(this);

    connect(m_fullBackBtn, &QPushButton::clicked, this, &Album::onFullBackClicked);
    connect(m_fullDelBtn,  &QPushButton::clicked, this, &Album::onFullDelClicked);

    // 长按删除菜单定时器
    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(500);
    connect(m_longPressTimer, &QTimer::timeout,
            this, &Album::onLongPressTimeout);

    ui->thumbList->viewport()->installEventFilter(this);

    loadImages();
}

Album::~Album()
{
    if (m_longPressTimer) m_longPressTimer->stop();
    delete ui;
}

void Album::initDir()
{
    QDir dir(QString(ALBUM_DIR));
    if (!dir.exists()) QDir().mkpath(QString(ALBUM_DIR));
}

void Album::loadImages()
{
    ui->thumbList->clear();
    m_paths.clear();
    refresh();
}

// ---------------- 增量刷新 ----------------
void Album::refresh()
{
    static const QStringList kImageSuffixes = {
        "jpg", "jpeg", "png", "bmp", "gif", "webp", "tif", "tiff"
    };

    if (m_fullscreen) return;

    QDir dir(QString(ALBUM_DIR));
    const QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    QSet<QString> diskFiles;
    for (const QFileInfo &fi : std::as_const(files)) {
        if (!kImageSuffixes.contains(fi.suffix().toLower())) continue;
        diskFiles.insert(fi.absoluteFilePath());
    }

    // 移除已不存在
    for (int i = ui->thumbList->count() - 1; i >= 0; --i) {
        QListWidgetItem *item = ui->thumbList->item(i);
        if (!diskFiles.contains(item->data(Qt::UserRole).toString()))
            delete ui->thumbList->takeItem(i);
    }

    // 重建 m_paths
    m_paths.clear();
    QSet<QString> existing;
    for (int i = 0; i < ui->thumbList->count(); ++i) {
        QString p = ui->thumbList->item(i)->data(Qt::UserRole).toString();
        m_paths.append(p);
        existing.insert(p);
    }

    // 添加新文件
    const int thumbSize = ui->thumbList->iconSize().width();
    for (const QFileInfo &fi : std::as_const(files)) {
        if (!kImageSuffixes.contains(fi.suffix().toLower())) continue;

        const QString absPath = fi.absoluteFilePath();
        if (existing.contains(absPath)) continue;

        QPixmap normal, pressed;
        makeThumbPair(absPath, thumbSize, normal, pressed);
        if (normal.isNull()) continue;

        auto *item = new QListWidgetItem(QIcon(normal), QString());
        item->setData(Qt::UserRole,     absPath);
        item->setData(Qt::UserRole + 1, normal);
        item->setData(Qt::UserRole + 2, pressed);
        item->setTextAlignment(Qt::AlignCenter);
        ui->thumbList->addItem(item);
        m_paths.append(absPath);
    }
}

// ---------------- 缩略图对：正方形裁剪 + 按下态 ----------------
void Album::makeThumbPair(const QString &path, int size,
                          QPixmap &normal, QPixmap &pressed) const
{
    normal  = QPixmap();
    pressed = QPixmap();

    QImageReader reader(path);
    reader.setAutoTransform(true);

    QSize sz = reader.size();
    if (sz.isValid() && size > 0) {
        // 裁剪到能覆盖 size*size 大小
        QSize needed = sz.scaled(size, size, Qt::KeepAspectRatioByExpanding);
        reader.setScaledSize(needed);
    }
    QImage img = reader.read();
    if (img.isNull()) return;

    QPixmap pix = QPixmap::fromImage(img);

    // 缩到至少 size×size
    if (pix.width() < size || pix.height() < size) {
        pix = pix.scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }

    // 中心裁剪成 size×size
    const int cx = (pix.width()  - size) / 2;
    const int cy = (pix.height() - size) / 2;
    QPixmap cropped = pix.copy(cx, cy, size, size);

    // ---- normal：裁剪版 + 1px 灰边 ----
    {
        QPixmap canvas = cropped;
        QPainter p(&canvas);
        QPen pen(QColor(0xFF, 0xFF, 0xFF));
        pen.setWidth(2);
        p.setPen(pen);
        p.drawRect(0, 0, size - 1, size - 1);
        p.end();
        normal = canvas;
    }

    // ---- pressed：半透明 ----
    {
        QPixmap canvas(size, size);
        canvas.fill(QColor(0xE8, 0xE8, 0xE8));
        QPainter p(&canvas);
        p.setOpacity(0.8);
        p.drawPixmap(0, 0, cropped);
        p.setOpacity(1.0);

        QPen pen(QColor(0xFF, 0xFF, 0xFF));
        pen.setWidth(2);
        p.setPen(pen);
        p.drawRect(0, 0, size - 1, size - 1);
        p.end();

        pressed = canvas;
    }
}

void Album::setItemPressed(QListWidgetItem *item, bool pressed)
{
    if (!item) return;
    const int role = pressed ? (Qt::UserRole + 2) : (Qt::UserRole + 1);
    QPixmap pix = item->data(role).value<QPixmap>();
    if (!pix.isNull())
        item->setIcon(QIcon(pix));
}

QPixmap Album::scaledFullPixmap(const QString &path) const
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage img = reader.read();
    if (img.isNull()) return QPixmap();

    QPixmap pix = QPixmap::fromImage(img);
    if (pix.width() > width() || pix.height() > height()) {
        pix = pix.scaled(width(), height(),
                         Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return pix;
}

QRect Album::targetFullRect(const QPixmap &pix) const
{
    return QRect((width() - pix.width()) / 2,
                 (height() - pix.height()) / 2,
                 pix.width(), pix.height());
}

QRect Album::thumbRectInOverlay(int index) const
{
    QListWidgetItem *item = ui->thumbList->item(index);
    if (!item) return QRect();

    QRect itemRect = ui->thumbList->visualItemRect(item);
    QPoint globalTL  = ui->thumbList->viewport()->mapToGlobal(itemRect.topLeft());
    QPoint overlayTL = m_overlay->mapFromGlobal(globalTL);

    int size = qMin(itemRect.width(), itemRect.height());
    if (size <= 0) size = ui->thumbList->iconSize().width();

    return QRect(overlayTL, QSize(size, size));
}

void Album::onThumbClicked(QListWidgetItem *item)
{
    if (!item || m_fullscreen) return;
    int index = ui->thumbList->row(item);
    if (index < 0 || index >= m_paths.count()) return;
    enterFullscreen(index);
}

void Album::enterFullscreen(int index)
{
    if (index < 0 || index >= m_paths.count()) return;

    QPixmap pix = scaledFullPixmap(m_paths[index]);
    if (pix.isNull()) return;

    m_currentIndex  = index;
    m_fullscreen    = true;
    m_dragPrepared  = false;

    QRect startRect = thumbRectInOverlay(index);
    QRect endRect   = targetFullRect(pix);

    m_fullImageNext->hide();
    m_fullImage->setPixmap(pix);
    m_fullImage->setGeometry(startRect);
    m_fullImage->show();

    m_fullBackBtn->hide();
    m_fullDelBtn->hide();

    m_overlay->setGeometry(0, 0, width(), height());
    // 覆盖同级组件
    m_overlay->raise();
    m_overlay->show();

    auto *anim = new QPropertyAnimation(m_fullImage, "geometry");
    anim->setDuration(320);
    anim->setStartValue(startRect);
    anim->setEndValue(endRect);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim, &QPropertyAnimation::finished, this, [this](){
        m_fullBackBtn->show();
        m_fullDelBtn->show();
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void Album::exitFullscreen()
{
    if (!m_fullscreen) return;
    m_fullscreen   = false;
    m_dragPrepared = false;

    m_fullBackBtn->hide();
    m_fullDelBtn->hide();
    m_fullImageNext->hide();
    m_fullImageNext->clear();

    QRect endRect;
    if (m_currentIndex >= 0 && m_currentIndex < ui->thumbList->count()) {
        ui->thumbList->scrollToItem(ui->thumbList->item(m_currentIndex),
                                    QAbstractItemView::EnsureVisible);
        endRect = thumbRectInOverlay(m_currentIndex);
    } else {
        endRect = QRect(width() / 2, height() / 2, 1, 1);
    }

    auto *anim = new QPropertyAnimation(m_fullImage, "geometry");
    anim->setDuration(280);
    anim->setStartValue(m_fullImage->geometry());
    anim->setEndValue(endRect);
    anim->setEasingCurve(QEasingCurve::InCubic);
    connect(anim, &QPropertyAnimation::finished, this, [this](){
        m_overlay->hide();
        m_fullImage->clear();
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void Album::onFullBackClicked() {
    exitFullscreen();
}

void Album::onFullDelClicked()
{
    if (m_currentIndex < 0)
        return;

    deleteAt(m_currentIndex);

    if (m_paths.isEmpty()) {
        exitFullscreen();
        return;
    }
    if (m_currentIndex >= m_paths.count())
        m_currentIndex = m_paths.count() - 1;

    QPixmap pix = scaledFullPixmap(m_paths[m_currentIndex]);
    if (pix.isNull()) {
        exitFullscreen();
        return;
    }

    m_fullImage->setPixmap(pix);
    m_fullImage->setGeometry(targetFullRect(pix));
}

void Album::deleteAt(int index)
{
    if (index < 0 || index >= m_paths.count()) return;
    QFile::remove(m_paths[index]);
    m_paths.removeAt(index);
    delete ui->thumbList->takeItem(index);
}

void Album::onLongPressTimeout()
{
    if (!m_pressedItem) return;

    QListWidgetItem *targetItem = m_pressedItem;
    m_pressedItem = nullptr;
    setItemPressed(targetItem, false);

    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setStyleSheet(R"(
        QMenu { background-color: #FFFFFF; border: 2px solid #E4E7EC;
                border-radius: 16px; padding: 8px; }
        QMenu::item { font-size: 16px; padding: 12px 16px;
                      color: #1E2A38; }
        QMenu::item:selected { background-color: #EBF2FE; color: #1E2A38; }
    )");

    QAction *wallpaperAction = menu->addAction(QStringLiteral("设为壁纸"));
    connect(wallpaperAction, &QAction::triggered, this, [this, targetItem]() {
        if (!targetItem) return;
        const int index = ui->thumbList->row(targetItem);
        if (index < 0 || index >= m_paths.count()) return;

        const QString srcPath = m_paths.at(index);
        const QString dstPath = QStringLiteral(WALLPAPER_PATH);

        // 确保目标目录存在
        QFileInfo dstInfo(dstPath);
        QDir().mkpath(dstInfo.absolutePath());

        // 若目标文件已存在，先删除再复制，避免 QFile::copy 因同名文件存在而失败
        if (QFile::exists(dstPath)) {
            QFile::remove(dstPath);
        }

        if (QFile::copy(srcPath, dstPath)) {
            emit wallpaperChanged(dstPath);
        }
    });

    QAction *deleteAction = menu->addAction(QStringLiteral("删除"));
    connect(deleteAction, &QAction::triggered, this, [this, targetItem]() {
        if (!targetItem) return;
        const int index = ui->thumbList->row(targetItem);
        deleteAt(index);
    });

    menu->exec(m_pressGlobalPos);
}

// ---------------- 事件过滤 ----------------
bool Album::eventFilter(QObject *obj, QEvent *event)
{
    // ===== 缩略图按下效果 + 长按删除 =====
    if (obj == ui->thumbList->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_pressedItem = ui->thumbList->itemAt(me->position().toPoint());
                if (m_pressedItem) {
                    m_pressGlobalPos = me->globalPosition().toPoint();
                    setItemPressed(m_pressedItem, true);
                    m_longPressTimer->start();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            if (m_longPressTimer->isActive()) {
                m_longPressTimer->stop();
                setItemPressed(m_pressedItem, false);
                m_pressedItem = nullptr;
            }
        }
    }

    // ===== 全屏拖动 =====
    if (m_fullscreen && obj == m_overlay) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_dragging     = true;
                m_dragPrepared = false;
                m_dragDirection = 0;
                m_dragStart    = me->pos();
                m_labelStart   = m_fullImage->pos();
            }
        }
        else if (event->type() == QEvent::MouseMove && m_dragging) {
            auto *me = static_cast<QMouseEvent *>(event);
            const int dx = me->pos().x() - m_dragStart.x();

            // 首次超过小阈值 → 准备下一张
            if (!m_dragPrepared && qAbs(dx) > 10 && m_paths.count() > 1) {
                m_dragDirection = (dx < 0) ? 1 : -1;   // 左拖=下一张，右拖=上一张
                const int newIndex =
                    (m_currentIndex + m_dragDirection + m_paths.count())
                    % m_paths.count();

                QPixmap nextPix = scaledFullPixmap(m_paths[newIndex]);
                if (!nextPix.isNull()) {
                    m_pendingPixmap = nextPix;

                    QRect nextTarget = targetFullRect(nextPix);

                    QRect nextStart = nextTarget;
                    if (m_dragDirection > 0) {
                        // 下一张从右侧屏幕外进入
                        nextStart.moveLeft(width()+(width()-nextTarget.width())/2);
                    } else {
                        // 上一张从左侧屏幕外进入
                        nextStart.moveLeft(-(width()+nextTarget.width())/2);
                    }
                    m_nextStartRect = nextStart;
                    m_nextEndRect = nextTarget;

                    m_fullImageNext->setPixmap(nextPix);
                    m_fullImageNext->setGeometry(nextStart);
                    m_fullImageNext->show();
                    m_dragPrepared = true;
                }
            }

            // 拖动过程中两张图同步跟随
            m_fullImage->move(m_labelStart.x() + dx, m_labelStart.y());
            if (m_dragPrepared) {
                m_fullImageNext->move(m_nextStartRect.x() + dx,
                                      m_nextStartRect.y());
            }
        }
        else if (event->type() == QEvent::MouseButtonRelease && m_dragging) {
            m_dragging = false;
            auto *me = static_cast<QMouseEvent *>(event);
            const int dx = me->pos().x() - m_dragStart.x();
            const int threshold = width() / 4;

            if (m_dragPrepared && qAbs(dx) > threshold) {
                // 两张图同时动画：当前图继续滑出，下一张图滑到中央
                QRect curEnd = m_fullImage->geometry();
                if (m_dragDirection > 0) {
                    curEnd.moveLeft(-(width()+m_fullImage->width())/2);
                } else {
                    curEnd.moveLeft(width()+(width()-m_fullImage->width())/2);
                }

                auto *curAnim = new QPropertyAnimation(m_fullImage, "geometry");
                curAnim->setDuration(220);
                curAnim->setStartValue(m_fullImage->geometry());
                curAnim->setEndValue(curEnd);
                curAnim->setEasingCurve(QEasingCurve::OutCubic);
                curAnim->start(QAbstractAnimation::DeleteWhenStopped);

                auto *nextAnim = new QPropertyAnimation(m_fullImageNext, "geometry");
                nextAnim->setDuration(220);
                nextAnim->setStartValue(m_fullImageNext->geometry());
                nextAnim->setEndValue(m_nextEndRect);
                nextAnim->setEasingCurve(QEasingCurve::OutCubic);
                connect(nextAnim, &QPropertyAnimation::finished, this, [this](){
                    // 交接：current 拿 next 的 pixmap
                    m_currentIndex = (m_currentIndex + m_dragDirection
                                      + m_paths.count()) % m_paths.count();
                    m_fullImage->setPixmap(m_pendingPixmap);
                    m_fullImage->setGeometry(m_nextEndRect);
                    m_fullImageNext->hide();
                    m_fullImageNext->clear();
                    m_dragPrepared = false;
                });
                nextAnim->start(QAbstractAnimation::DeleteWhenStopped);
            } else {
                // 未超过阈值 → 两张图回弹
                QPixmap pix = scaledFullPixmap(m_paths.value(m_currentIndex));
                if (!pix.isNull()) {
                    auto *curAnim = new QPropertyAnimation(m_fullImage, "geometry");
                    curAnim->setDuration(200);
                    curAnim->setStartValue(m_fullImage->geometry());
                    curAnim->setEndValue(targetFullRect(pix));
                    curAnim->setEasingCurve(QEasingCurve::OutCubic);
                    curAnim->start(QAbstractAnimation::DeleteWhenStopped);
                }

                if (m_dragPrepared) {
                    auto *nextAnim = new QPropertyAnimation(m_fullImageNext, "geometry");
                    nextAnim->setDuration(200);
                    nextAnim->setStartValue(m_fullImageNext->geometry());
                    nextAnim->setEndValue(m_nextStartRect);
                    nextAnim->setEasingCurve(QEasingCurve::OutCubic);
                    connect(nextAnim, &QPropertyAnimation::finished, this, [this](){
                        m_fullImageNext->hide();
                        m_fullImageNext->clear();
                        m_dragPrepared = false;
                    });
                    nextAnim->start(QAbstractAnimation::DeleteWhenStopped);
                }
            }
        }
    }

    return QDialog::eventFilter(obj, event);
}

void Album::resizeEvent(QResizeEvent *e)
{
    QDialog::resizeEvent(e);
    if (m_overlay) m_overlay->setGeometry(0, 0, width(), height());
}