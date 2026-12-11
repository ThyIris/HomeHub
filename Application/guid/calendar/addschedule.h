#ifndef ADDSCHEDULE_H
#define ADDSCHEDULE_H

#include <QDialog>
#include <QTime>
#include <QPointer>

class QQuickWidget;

namespace Ui {
class AddSchedule;
}

class AddSchedule : public QDialog
{
    Q_OBJECT

public:
    explicit AddSchedule(QWidget *parent = nullptr);
    ~AddSchedule();

    QTime   selectedTime() const;
    QString info() const;

signals:
    void scheduleConfirmed(const QTime &time, const QString &info);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void setupVirtualKeyboard();
    void updateVirtualKeyboardVisibility();

    Ui::AddSchedule *ui;
    QPointer<QQuickWidget> m_keyboardWidget;
    int origin_width = 0;
    int origin_height = 0;
    bool m_kbExpanded = false;   // 弹窗是否为键盘临时拉高过
};

#endif // ADDSCHEDULE_H