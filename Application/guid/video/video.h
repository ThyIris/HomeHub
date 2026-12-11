#ifndef VIDEO_H
#define VIDEO_H

#include <QDialog>
#include <QPoint>
#include <QStringList>

class QTimer;
class QMenu;
class QAction;
class QListWidgetItem;

namespace Ui {
class Video;
}

class Video : public QDialog
{
    Q_OBJECT

public:
    QDialog *video_window;

    explicit Video(QWidget *parent = nullptr);
    ~Video();

    void refresh();
    void exitVideo();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onItemClicked(QListWidgetItem *item);
    void onPlayToggled(bool checked);
    void onPrevClicked();
    void onNextClicked();
    void onTimerTimeout();
    void onLongPressTimeout();

    void onProgressSliderSliderReleased();

private:
    void initDir();
    QString findThumb(const QString &videoPath) const;
    void deleteAt(int index);
    QString formatTime(int seconds) const;
    void updateTimeLabel();

    Ui::Video *ui;
    QTimer     *m_progressTimer = nullptr;
    QStringList m_videoPaths;
    bool replay = false;

    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint           m_pressGlobalPos;
};

#endif // VIDEO_H