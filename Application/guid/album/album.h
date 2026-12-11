// ==================== album.h ====================
#ifndef ALBUM_H
#define ALBUM_H

#include <QDialog>
#include <QPoint>
#include <QRect>
#include <QStringList>
#include <QPixmap>

class QLabel;
class QPushButton;
class QListWidget;
class QListWidgetItem;
class QTimer;
class QMenu;
class QAction;
class QResizeEvent;

namespace Ui {
class Album;
}

class Album : public QDialog
{
    Q_OBJECT

public:
    explicit Album(QWidget *parent = nullptr);
    ~Album();

    void refresh();

    bool    BackToCamera = false;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void resizeEvent(QResizeEvent *e) override;

private slots:
    void onThumbClicked(QListWidgetItem *item);
    void onLongPressTimeout();
    void onFullBackClicked();
    void onFullDelClicked();

private:
    void initDir();
    void loadImages();

    void makeThumbPair(const QString &path, int size,
                       QPixmap &normal, QPixmap &pressed) const;
    QPixmap scaledFullPixmap(const QString &path) const;
    QRect   targetFullRect(const QPixmap &pix) const;
    QRect   thumbRectInOverlay(int index) const;

    void enterFullscreen(int index);
    void exitFullscreen();
    void deleteAt(int index);
    void setItemPressed(QListWidgetItem *item, bool pressed);

    Ui::Album *ui;

    QStringList m_paths;
    int  m_currentIndex = -1;
    bool m_fullscreen   = false;

    QWidget     *m_overlay      = nullptr;
    QLabel      *m_fullImage    = nullptr;
    QLabel      *m_fullImageNext = nullptr;
    QPushButton *m_fullBackBtn  = nullptr;
    QPushButton *m_fullDelBtn   = nullptr;

    // 拖动切换
    bool    m_dragging = false;
    bool    m_dragPrepared = false;     // 是否已经准备好下一张
    int     m_dragDirection = 0;        // 1=向左拖（下一张），-1=向右拖（上一张）
    QPoint  m_dragStart;                // 按下时鼠标位置（overlay 局部坐标）
    QPoint  m_labelStart;               // 按下时当前图左上角
    QRect   m_nextStartRect;            // 下一张图的初始位置（屏幕外）
    QRect   m_nextEndRect;              // 下一张图的最终位置（屏幕中央）
    QPixmap m_pendingPixmap;            // 下一张图缓存（避免 QLabel::pixmap() 版本差异）

    // 长按删除
    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint           m_pressGlobalPos;

signals:
    void wallpaperChanged(const QString &wallpaperPath);
    void backToShowCamera();

};

#endif // ALBUM_H