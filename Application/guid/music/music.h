// ==================== music.h ====================
#ifndef MUSIC_H
#define MUSIC_H

#include <QDialog>
#include <QPoint>

class QTimer;
class QMenu;
class QAction;
class QListWidgetItem;

namespace Ui {
class Music;
}

class Music : public QDialog
{
    Q_OBJECT

public:
    explicit Music(QWidget *parent = nullptr);
    void loadMusicFiles();
    void exitMusic();
    ~Music();

public slots:
    void onMusicOn(bool on);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onProgressTimeout();
    void onPrevClicked();
    void onNextClicked();
    void onPlayPauseToggled(bool checked);
    void onMusicItemClicked(QListWidgetItem *item);

    void onProgressSliderSliderReleased();

private:
    void initMusicDir();
    QString formatPlayTime(int seconds) const;
    void updatePlayTimeLabel();
    void showItemSelect();

    Ui::Music *ui;
    QTimer *m_progressTimer = nullptr;
    bool    m_playing       = false;
    bool    replay          = false;
    QString m_currentMusicPath;

    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint           m_pressGlobalPos;
};

#endif // MUSIC_H