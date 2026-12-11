#ifndef MONITOR_H
#define MONITOR_H

#include <QDialog>

namespace Ui {
class Monitor;
}

class Monitor : public QDialog
{
    Q_OBJECT

public:
    explicit Monitor(QWidget *parent = nullptr);
    void set_opacity(qreal opacity);
    ~Monitor();

private slots:
    void onCaptureBtnToggled(bool checked);

private:
    Ui::Monitor *ui;
};

#endif // MONITOR_H
