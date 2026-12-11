#ifndef CALENDAR_H
#define CALENDAR_H

#include <QDialog>
#include <QDateTime>
#include <QList>
#include <QPointer>

class QTimer;
class QListWidgetItem;
class QMenu;
class QAction;
class QQuickWidget;

namespace Ui {
class Calendar;
}

struct ScheduleItem {
    QDateTime datetime;
    QString   info;
    bool      triggered = false;
};

class Calendar : public QDialog
{
    Q_OBJECT

public:
    explicit Calendar(QWidget *parent = nullptr);
    ~Calendar();
    void setupVirtualKeyboard();

    QList<ScheduleItem> allSchedules() const;
    void refreshDate();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onDateChanged();
    void onAddClicked();
    void onTick();
    void onLongPressTimeout();
    void addSchedule(const QDateTime &datetime, const QString &info);

private:
    void    loadFromFile();
    void    saveToFile();
    void    refreshList();
    QString formatTimeLabel(const QDateTime &dt) const;

    void updateVirtualKeyboardVisibility();

    Ui::Calendar        *ui;
    QList<ScheduleItem>  m_items;
    QTimer              *m_timer = nullptr;

    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint           m_pressGlobalPos;

    QPointer<QQuickWidget> m_keyboardWidget;
};

#endif // CALENDAR_H