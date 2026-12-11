// ==================== record.h ====================
#ifndef RECORD_H
#define RECORD_H

#include <QDialog>
#include <QPoint>

class QTimer;
class QMenu;
class QAction;
class QListWidgetItem;

namespace Ui {
class Record;
}

class Record : public QDialog
{
    Q_OBJECT

public:
    explicit Record(QWidget *parent = nullptr);
    void loadRecordFiles();
    void clearDurationLabel();
    void exitRecord();
    ~Record();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onTimerTimeout();
    void onPlayProgressTimeout();
    void onStartStopToggled(bool checked);
    void onPauseResumeToggled(bool checked);
    void onRecordItemClicked(QListWidgetItem *item);

    void onProgressSliderSliderReleased();

private:
    void initRecordDir();
    void updateDurationLabel();
    void updatePlayTimeLabel();
    QString formatTime(int seconds) const;
    QString formatPlayTime(int seconds) const;

    Ui::Record *ui;

    QTimer *m_timer = nullptr;
    int     m_durationSec = 0;
    bool    m_recording   = false;
    bool    m_paused      = false;

    QTimer *m_playTimer  = nullptr;
    bool    m_playing    = false;
    bool    m_playPaused = false;
    QString m_currentPlayPath;

    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint           m_pressGlobalPos;
};

#endif // RECORD_H