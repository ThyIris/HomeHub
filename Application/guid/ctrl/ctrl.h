#ifndef CTRL_H
#define CTRL_H

#include <QDialog>

namespace Ui {
class Ctrl;
}

class Ctrl : public QDialog
{
    Q_OBJECT

public:
    explicit Ctrl(QWidget *parent = nullptr);
    ~Ctrl();

public slots:
    void onLightStripOn(bool on);

private slots:
    void onLightSwitchCheckStateChanged(const Qt::CheckState &arg1);

    void onVoiceSwitchCheckStateChanged(const Qt::CheckState &arg1);

    void onSmokeSliderSliderReleased();

    void onComboBuzzerIntervalCurrentIndexChanged(int index);

    void onComboBuzzerCountCurrentIndexChanged(int index);

private:
    Ui::Ctrl *ui;
};

#endif // CTRL_H
