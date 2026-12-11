/********************************************************************************
** Form generated from reading UI file 'monitor.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MONITOR_H
#define UI_MONITOR_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Monitor
{
public:
    QHBoxLayout *horizontalLayout;
    QFrame *frame;
    QHBoxLayout *horizontalLayout_2;
    QSpacerItem *horizontalSpacer;
    QVBoxLayout *verticalLayout;
    QSpacerItem *verticalSpacer_3;
    QLabel *label;
    QLabel *label_2;
    QSpacerItem *verticalSpacer_4;
    QSpacerItem *horizontalSpacer_2;
    QSpacerItem *horizontalSpacer_3;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *closeBtn;
    QSpacerItem *verticalSpacer_2;
    QPushButton *captureBtn;
    QSpacerItem *verticalSpacer;
    QPushButton *closeBtn_2;

    void setupUi(QWidget *Monitor)
    {
        if (Monitor->objectName().isEmpty())
            Monitor->setObjectName("Monitor");
        Monitor->resize(1024, 600);
        Monitor->setMinimumSize(QSize(1024, 600));
        Monitor->setMaximumSize(QSize(1024, 600));
        Monitor->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223\357\274\210\351\242\204\350\247\210\345\214\272\350\203\214\346\231\257\357\274\214\346\215\242\346\210\220\350\207\252\345\267\261\347\232\204\347\233\270\346\234\272\347\224\273\351\235\242\345\215\263\345\217\257\357\274\211 ================= */\n"
"QWidget#Monitor {\n"
"    background-color: #000000;\n"
"}\n"
"\n"
"QFrame#frame {\n"
"    background-color: rgba(255, 255, 255, 120);\n"
"}\n"
"\n"
"QLabel {\n"
"	color:#000000;\n"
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
"    font-size"
                        ": 16px;\n"
"}\n"
"\n"
"/* \345\205\263\351\227\255\357\274\232\351\200\217\346\230\216\345\272\225\357\274\214\345\234\206\345\275\242 */\n"
"QPushButton#closeBtn {\n"
"    border-radius: 24px;\n"
"    background-color: rgba(60, 60, 60, 200);\n"
"    font-size: 20px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* \346\213\215\347\205\247\357\274\232\345\234\206\345\275\242\345\244\247\346\214\211\351\222\256 */\n"
"QPushButton#captureBtn {\n"
"    border-image:url(:/pics/Icons/pics/Icons/record_start.png);\n"
"    border-radius: 36px;\n"
"    background-color: rgba(255, 255, 255, 255);\n"
"    border: 0px solid #DDDDDD;\n"
"}\n"
"\n"
"QPushButton#captureBtn:checked {\n"
"    border-image:url(:/pics/Icons/pics/Icons/record_stop.png);\n"
"    border-radius: 36px;\n"
"    background-color:  rgba(255, 255, 255, 255);\n"
"    border: 0px solid #DDDDDD;\n"
"}\n"
"\n"
"QPushButton#closeBtn_2 {\n"
"    border:0;\n"
"    background:transparent;\n"
"}\n"
""));
        horizontalLayout = new QHBoxLayout(Monitor);
        horizontalLayout->setSpacing(0);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        frame = new QFrame(Monitor);
        frame->setObjectName("frame");
        frame->setMinimumSize(QSize(928, 0));
        frame->setMaximumSize(QSize(928, 16777215));
        frame->setFrameShape(QFrame::Shape::StyledPanel);
        frame->setFrameShadow(QFrame::Shadow::Raised);
        horizontalLayout_2 = new QHBoxLayout(frame);
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        horizontalSpacer = new QSpacerItem(257, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer);

        verticalLayout = new QVBoxLayout();
        verticalLayout->setSpacing(32);
        verticalLayout->setObjectName("verticalLayout");
        verticalSpacer_3 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(verticalSpacer_3);

        label = new QLabel(frame);
        label->setObjectName("label");
        QFont font;
        font.setPointSize(32);
        label->setFont(font);
        label->setAlignment(Qt::AlignmentFlag::AlignCenter);

        verticalLayout->addWidget(label);

        label_2 = new QLabel(frame);
        label_2->setObjectName("label_2");
        label_2->setFont(font);
        label_2->setAlignment(Qt::AlignmentFlag::AlignCenter);

        verticalLayout->addWidget(label_2);

        verticalSpacer_4 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(verticalSpacer_4);


        horizontalLayout_2->addLayout(verticalLayout);

        horizontalSpacer_2 = new QSpacerItem(257, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer_2);


        horizontalLayout->addWidget(frame);

        horizontalSpacer_3 = new QSpacerItem(0, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_3);

        sideBar = new QFrame(Monitor);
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

        verticalSpacer_2 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sideBarLayout->addItem(verticalSpacer_2);

        captureBtn = new QPushButton(sideBar);
        captureBtn->setObjectName("captureBtn");
        captureBtn->setMinimumSize(QSize(72, 72));
        captureBtn->setMaximumSize(QSize(72, 72));
        captureBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        captureBtn->setCheckable(true);
        captureBtn->setChecked(false);

        sideBarLayout->addWidget(captureBtn, 0, Qt::AlignmentFlag::AlignHCenter);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sideBarLayout->addItem(verticalSpacer);

        closeBtn_2 = new QPushButton(sideBar);
        closeBtn_2->setObjectName("closeBtn_2");
        closeBtn_2->setMinimumSize(QSize(48, 48));
        closeBtn_2->setMaximumSize(QSize(48, 48));
        closeBtn_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        sideBarLayout->addWidget(closeBtn_2);


        horizontalLayout->addWidget(sideBar);


        retranslateUi(Monitor);

        QMetaObject::connectSlotsByName(Monitor);
    } // setupUi

    void retranslateUi(QWidget *Monitor)
    {
        Monitor->setWindowTitle(QCoreApplication::translate("Monitor", "\347\233\221\346\216\247", nullptr));
        label->setText(QCoreApplication::translate("Monitor", "\345\275\225\345\210\266\350\247\206\351\242\221\345\210\260\346\234\254\345\234\260", nullptr));
        label_2->setText(QCoreApplication::translate("Monitor", "\346\232\202\344\270\215\346\224\257\346\214\201\345\256\236\346\227\266\346\230\276\347\244\272", nullptr));
        closeBtn->setText(QCoreApplication::translate("Monitor", "X", nullptr));
        captureBtn->setText(QString());
        closeBtn_2->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Monitor: public Ui_Monitor {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MONITOR_H
