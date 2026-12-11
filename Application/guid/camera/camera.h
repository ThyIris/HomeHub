#ifndef CAMERA_H
#define CAMERA_H

#include <QDialog>

namespace Ui {
class Camera;
}

class Camera : public QDialog
{
    Q_OBJECT

public:
    explicit Camera(QWidget *parent = nullptr);
    ~Camera();

private slots:
    void onCaptureBtnClicked();

    void onAlbumBtnClicked();

private:
    Ui::Camera *ui;

signals:
    void showAlbum();
};

#endif // CAMERA_H
