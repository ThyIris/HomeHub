/********************************************************************************
** Form generated from reading UI file 'camera.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CAMERA_H
#define UI_CAMERA_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Camera
{
public:
    QHBoxLayout *mainLayout;
    QSpacerItem *previewSpacer;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *closeBtn;
    QSpacerItem *sideTopSpacer;
    QPushButton *captureBtn;
    QSpacerItem *sideBottomSpacer;
    QPushButton *albumBtn;

    void setupUi(QWidget *Camera)
    {
        if (Camera->objectName().isEmpty())
            Camera->setObjectName("Camera");
        Camera->resize(1024, 600);
        Camera->setMinimumSize(QSize(1024, 600));
        Camera->setMaximumSize(QSize(1024, 600));
        Camera->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223\357\274\210\351\242\204\350\247\210\345\214\272\350\203\214\346\231\257\357\274\214\346\215\242\346\210\220\350\207\252\345\267\261\347\232\204\347\233\270\346\234\272\347\224\273\351\235\242\345\215\263\345\217\257\357\274\211 ================= */\n"
"QWidget#Camera {\n"
"    background-color: #000000;\n"
"}\n"
"\n"
"/* ================= \345\217\263\344\276\247\347\253\226\346\240\217 ================= */\n"
"QFrame#sideBar {\n"
"    background-color: rgba(30, 30, 30, 100);\n"
"    border-left: 1px solid #333333;\n"
"}\n"
"\n"
"/* ================= \351\200\232\347\224\250\346\214\211\351\222\256\345\237\272\347\241\200\346\240\267\345\274\217 ================= */\n"
"QPushButton#closeBtn,\n"
"QPushButton#captureBtn,\n"
"QPushButton#albumBtn {\n"
"    border: none;\n"
"    background: transparent;\n"
"    color: #FFFFFF;\n"
"    font-size: 16px;\n"
"}\n"
"\n"
"/* \345\205\263\351\227\255\357\274\232\351\200\217\346\230\216\345\272\225\357\274\214\345\234\206\345\275"
                        "\242 */\n"
"QPushButton#closeBtn {\n"
"    border-radius: 24px;\n"
"    background-color: rgba(60, 60, 60, 100);\n"
"    font-size: 20px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* \346\213\215\347\205\247\357\274\232\345\234\206\345\275\242\345\244\247\346\214\211\351\222\256 */\n"
"QPushButton#captureBtn {\n"
"    border-radius: 36px;\n"
"    background-color: rgba(255, 255, 255, 180);\n"
"    border: 4px solid #DDDDDD;\n"
"    font-size: 16px;\n"
"    color: #1E2A38;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* \347\233\270\345\206\214\357\274\232\345\234\206\345\275\242 */\n"
"QPushButton#albumBtn {\n"
"    border-radius: 28px;\n"
"    background-color: rgba(60, 60, 60, 100);\n"
"    font-size: 14px;\n"
"    color: #FFFFFF;\n"
"}\n"
""));
        mainLayout = new QHBoxLayout(Camera);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 0);
        previewSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        mainLayout->addItem(previewSpacer);

        sideBar = new QFrame(Camera);
        sideBar->setObjectName("sideBar");
        sideBar->setMinimumSize(QSize(96, 0));
        sideBar->setMaximumSize(QSize(140, 16777215));
        sideBar->setFrameShape(QFrame::Shape::NoFrame);
        sideBarLayout = new QVBoxLayout(sideBar);
        sideBarLayout->setSpacing(0);
        sideBarLayout->setObjectName("sideBarLayout");
        sideBarLayout->setContentsMargins(0, 24, 0, 24);
        closeBtn = new QPushButton(sideBar);
        closeBtn->setObjectName("closeBtn");
        closeBtn->setMinimumSize(QSize(48, 48));
        closeBtn->setMaximumSize(QSize(48, 48));
        closeBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        sideBarLayout->addWidget(closeBtn, 0, Qt::AlignmentFlag::AlignHCenter);

        sideTopSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sideBarLayout->addItem(sideTopSpacer);

        captureBtn = new QPushButton(sideBar);
        captureBtn->setObjectName("captureBtn");
        captureBtn->setMinimumSize(QSize(72, 72));
        captureBtn->setMaximumSize(QSize(72, 72));
        captureBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        sideBarLayout->addWidget(captureBtn, 0, Qt::AlignmentFlag::AlignHCenter);

        sideBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sideBarLayout->addItem(sideBottomSpacer);

        albumBtn = new QPushButton(sideBar);
        albumBtn->setObjectName("albumBtn");
        albumBtn->setMinimumSize(QSize(56, 56));
        albumBtn->setMaximumSize(QSize(56, 56));
        albumBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        sideBarLayout->addWidget(albumBtn, 0, Qt::AlignmentFlag::AlignHCenter);


        mainLayout->addWidget(sideBar);


        retranslateUi(Camera);

        QMetaObject::connectSlotsByName(Camera);
    } // setupUi

    void retranslateUi(QWidget *Camera)
    {
        Camera->setWindowTitle(QCoreApplication::translate("Camera", "\347\233\270\346\234\272", nullptr));
        closeBtn->setText(QCoreApplication::translate("Camera", "X", nullptr));
        captureBtn->setText(QString());
        albumBtn->setText(QCoreApplication::translate("Camera", "\347\233\270\345\206\214", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Camera: public Ui_Camera {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CAMERA_H
