/********************************************************************************
** Form generated from reading UI file 'widget.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIDGET_H
#define UI_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Widget
{
public:
    QVBoxLayout *mainLayout;
    QWidget *statusBar;
    QHBoxLayout *statusLayout;
    QLabel *timeLabel;
    QSpacerItem *statusSpacer;
    QLabel *statusLabel;
    QWidget *contentArea;
    QVBoxLayout *contentLayout;
    QSpacerItem *vSpacerTop;
    QWidget *rowWidget;
    QHBoxLayout *rowLayout;
    QSpacerItem *hSpacerLeft;
    QWidget *gridContainer;
    QGridLayout *appGrid;
    QWidget *appContainer_1;
    QVBoxLayout *appContainerLayout_1;
    QPushButton *MusicBtn;
    QLabel *lbl_app_1;
    QWidget *appContainer_6;
    QVBoxLayout *appContainerLayout_6;
    QPushButton *MonitorBtn;
    QLabel *lbl_app_6;
    QWidget *appContainer_7;
    QVBoxLayout *appContainerLayout_7;
    QPushButton *DataTransferBtn;
    QLabel *lbl_app_7;
    QWidget *appContainer_8;
    QVBoxLayout *appContainerLayout_8;
    QPushButton *CalendarBtn;
    QLabel *lbl_app_8;
    QWidget *appContainer_2;
    QVBoxLayout *appContainerLayout_2;
    QPushButton *RecordBtn;
    QLabel *lbl_app_2;
    QWidget *appContainer_4;
    QVBoxLayout *appContainerLayout_4;
    QPushButton *VideoBtn;
    QLabel *lbl_app_4;
    QWidget *appContainer_5;
    QVBoxLayout *appContainerLayout_5;
    QPushButton *CameraBtn;
    QLabel *lbl_app_5;
    QWidget *appContainer_3;
    QVBoxLayout *appContainerLayout_3;
    QPushButton *AlbumBtn;
    QLabel *lbl_app_3;
    QSpacerItem *hSpacerRight;
    QSpacerItem *vSpacerBottom;
    QWidget *dockBar;
    QHBoxLayout *dockLayout;
    QSpacerItem *dockLeftSpacer;
    QWidget *dockWidget;
    QHBoxLayout *horizontalLayout;
    QWidget *dockContainer_1;
    QVBoxLayout *dockContainerLayout_1;
    QPushButton *SettingBtn;
    QLabel *lbl_dock_1;
    QWidget *dockContainer_2;
    QVBoxLayout *dockContainerLayout_2;
    QPushButton *NoteBtn;
    QLabel *lbl_dock_2;
    QWidget *dockContainer_3;
    QVBoxLayout *dockContainerLayout_3;
    QPushButton *SensorBtn;
    QLabel *lbl_dock_3;
    QWidget *dockContainer_4;
    QVBoxLayout *dockContainerLayout_4;
    QPushButton *CtrlBtn;
    QLabel *lbl_dock_4;
    QSpacerItem *dockRightSpacer;

    void setupUi(QWidget *Widget)
    {
        if (Widget->objectName().isEmpty())
            Widget->setObjectName("Widget");
        Widget->resize(1024, 600);
        QSizePolicy sizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(Widget->sizePolicy().hasHeightForWidth());
        Widget->setSizePolicy(sizePolicy);
        Widget->setMinimumSize(QSize(512, 300));
        Widget->setMaximumSize(QSize(1024, 600));
        Widget->setAutoFillBackground(false);
        Widget->setStyleSheet(QString::fromUtf8("/* ========== \346\225\264\344\275\223\350\203\214\346\231\257\357\274\210\346\215\242\346\210\220\350\207\252\345\267\261\347\232\204\350\203\214\346\231\257\345\233\276\357\274\211 ========== */\n"
"QWidget#Widget {\n"
"    image: url(:/pics/MainBackground/pics/MainBackground/Background1.png) 0 0 0 0 stretch stretch;\n"
"}\n"
"\n"
"/* ========== \351\241\266\351\203\250\347\212\266\346\200\201\346\240\217 ========== */\n"
"QWidget#statusBar {\n"
"    background-color: rgba(0, 0, 0, 100);\n"
"}\n"
"QLabel#timeLabel,\n"
"QLabel#statusLabel {\n"
"    color: #FFFFFF;\n"
"    font-size: 20px;\n"
"    font-weight: bold;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ========== \345\233\276\346\240\207\344\270\213\346\226\271\346\226\207\345\255\227\346\240\207\347\255\276\357\274\210\346\226\260\345\242\236\357\274\214\351\200\232\350\277\207\345\212\250\346\200\201\345\261\236\346\200\247 appTextLabel \345\214\271\351\205\215\357\274\211 ========== */\n"
"QLabel[appTextLabel=\"true\"] {\n"
"    color: #FFFFFF"
                        ";\n"
"    font-size: 12px;\n"
"    background: transparent;\n"
"    padding: 0;\n"
"}\n"
"\n"
"/* ========== 2x5 \345\272\224\347\224\250\346\214\211\351\222\256\357\274\210\345\233\276\347\211\207\350\267\257\345\276\204\350\207\252\345\267\261\346\224\271\357\274\211 ========== */\n"
"QPushButton#MusicBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/offline-music-player-256.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#RecordBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/recorder.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#AlbumBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/photoview.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#VideoBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/ai-video-maker-renderforest-256.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#CameraBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/camera.png)  0 0 0 0 "
                        "stretch stretch; }\n"
"QPushButton#MonitorBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/aotol-page-monitor-256.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#DataTransferBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/pji-database-256.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#CalendarBtn  { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/reminders-256.png)  0 0 0 0 stretch stretch; }\n"
"QPushButton#btn_app_9  { border: none; background: transparent; image:   0 0 0 0 stretch stretch; }\n"
"QPushButton#btn_app_10 { border: none; background: transparent; image:  0 0 0 0 stretch stretch; }\n"
"\n"
"/* ========== \345\272\225\351\203\250 Dock \346\214\211\351\222\256\357\274\210\345\233\276\347\211\207\350\267\257\345\276\204\350\207\252\345\267\261\346\224\271\357\274\211 ========== */\n"
"QWidget#dockWidget {\n"
"    background-color: rgba(182, 182, 182, 80);\n"
"    border-radius: 36px;\n"
"}\n"
"QPushButton#S"
                        "ettingBtn { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/settings.png) 0 0 0 0 stretch stretch; }\n"
"QPushButton#NoteBtn { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/notepad.png) 0 0 0 0 stretch stretch; }\n"
"QPushButton#SensorBtn { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/dashboard.png) 0 0 0 0 stretch stretch; }\n"
"QPushButton#CtrlBtn { border: none; background: transparent; image: url(:/pics/Icons/pics/Icons/smart-home-remote-control-256.png) 0 0 0 0 stretch stretch; }\n"
"\n"
"/* \346\214\211\344\270\213\346\227\266\350\275\273\345\276\256\347\274\251\345\260\217\345\217\215\351\246\210\357\274\210\345\217\257\351\200\211\357\274\211 */\n"
"QPushButton:pressed {\n"
"    padding: 2px;\n"
"}\n"
""));
        mainLayout = new QVBoxLayout(Widget);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 8);
        statusBar = new QWidget(Widget);
        statusBar->setObjectName("statusBar");
        QSizePolicy sizePolicy1(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Fixed);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(statusBar->sizePolicy().hasHeightForWidth());
        statusBar->setSizePolicy(sizePolicy1);
        statusBar->setMinimumSize(QSize(0, 32));
        statusBar->setMaximumSize(QSize(16777215, 32));
        statusLayout = new QHBoxLayout(statusBar);
        statusLayout->setSpacing(0);
        statusLayout->setObjectName("statusLayout");
        statusLayout->setContentsMargins(24, 0, 24, 0);
        timeLabel = new QLabel(statusBar);
        timeLabel->setObjectName("timeLabel");
        QFont font;
        font.setBold(true);
        timeLabel->setFont(font);
        timeLabel->setAlignment(Qt::AlignmentFlag::AlignLeft|Qt::AlignmentFlag::AlignVCenter);

        statusLayout->addWidget(timeLabel);

        statusSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        statusLayout->addItem(statusSpacer);

        statusLabel = new QLabel(statusBar);
        statusLabel->setObjectName("statusLabel");
        statusLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        statusLayout->addWidget(statusLabel);


        mainLayout->addWidget(statusBar);

        contentArea = new QWidget(Widget);
        contentArea->setObjectName("contentArea");
        sizePolicy.setHeightForWidth(contentArea->sizePolicy().hasHeightForWidth());
        contentArea->setSizePolicy(sizePolicy);
        contentLayout = new QVBoxLayout(contentArea);
        contentLayout->setSpacing(0);
        contentLayout->setObjectName("contentLayout");
        contentLayout->setContentsMargins(0, 0, 0, 0);
        vSpacerTop = new QSpacerItem(20, 48, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        contentLayout->addItem(vSpacerTop);

        rowWidget = new QWidget(contentArea);
        rowWidget->setObjectName("rowWidget");
        sizePolicy.setHeightForWidth(rowWidget->sizePolicy().hasHeightForWidth());
        rowWidget->setSizePolicy(sizePolicy);
        rowWidget->setMaximumSize(QSize(16777215, 360));
        rowLayout = new QHBoxLayout(rowWidget);
        rowLayout->setSpacing(0);
        rowLayout->setObjectName("rowLayout");
        rowLayout->setContentsMargins(0, 0, 0, 0);
        hSpacerLeft = new QSpacerItem(20, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        rowLayout->addItem(hSpacerLeft);

        gridContainer = new QWidget(rowWidget);
        gridContainer->setObjectName("gridContainer");
        sizePolicy.setHeightForWidth(gridContainer->sizePolicy().hasHeightForWidth());
        gridContainer->setSizePolicy(sizePolicy);
        gridContainer->setMinimumSize(QSize(400, 100));
        gridContainer->setMaximumSize(QSize(900, 400));
        appGrid = new QGridLayout(gridContainer);
        appGrid->setObjectName("appGrid");
        appGrid->setHorizontalSpacing(128);
        appGrid->setVerticalSpacing(72);
        appGrid->setContentsMargins(0, 0, 0, 0);
        appContainer_1 = new QWidget(gridContainer);
        appContainer_1->setObjectName("appContainer_1");
        QSizePolicy sizePolicy2(QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Fixed);
        sizePolicy2.setHorizontalStretch(0);
        sizePolicy2.setVerticalStretch(0);
        sizePolicy2.setHeightForWidth(appContainer_1->sizePolicy().hasHeightForWidth());
        appContainer_1->setSizePolicy(sizePolicy2);
        appContainer_1->setMinimumSize(QSize(80, 100));
        appContainer_1->setMaximumSize(QSize(80, 100));
        appContainerLayout_1 = new QVBoxLayout(appContainer_1);
        appContainerLayout_1->setSpacing(4);
        appContainerLayout_1->setObjectName("appContainerLayout_1");
        appContainerLayout_1->setContentsMargins(0, 0, 0, 0);
        MusicBtn = new QPushButton(appContainer_1);
        MusicBtn->setObjectName("MusicBtn");
        MusicBtn->setMinimumSize(QSize(80, 80));
        MusicBtn->setMaximumSize(QSize(80, 80));
        MusicBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_1->addWidget(MusicBtn);

        lbl_app_1 = new QLabel(appContainer_1);
        lbl_app_1->setObjectName("lbl_app_1");
        lbl_app_1->setFont(font);
        lbl_app_1->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_1->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_1->addWidget(lbl_app_1);


        appGrid->addWidget(appContainer_1, 0, 0, 1, 1);

        appContainer_6 = new QWidget(gridContainer);
        appContainer_6->setObjectName("appContainer_6");
        sizePolicy2.setHeightForWidth(appContainer_6->sizePolicy().hasHeightForWidth());
        appContainer_6->setSizePolicy(sizePolicy2);
        appContainer_6->setMinimumSize(QSize(80, 100));
        appContainer_6->setMaximumSize(QSize(80, 100));
        appContainerLayout_6 = new QVBoxLayout(appContainer_6);
        appContainerLayout_6->setSpacing(4);
        appContainerLayout_6->setObjectName("appContainerLayout_6");
        appContainerLayout_6->setContentsMargins(0, 0, 0, 0);
        MonitorBtn = new QPushButton(appContainer_6);
        MonitorBtn->setObjectName("MonitorBtn");
        MonitorBtn->setMinimumSize(QSize(80, 80));
        MonitorBtn->setMaximumSize(QSize(80, 80));
        MonitorBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_6->addWidget(MonitorBtn);

        lbl_app_6 = new QLabel(appContainer_6);
        lbl_app_6->setObjectName("lbl_app_6");
        QFont font1;
        font1.setBold(true);
        font1.setUnderline(false);
        lbl_app_6->setFont(font1);
        lbl_app_6->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_6->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_6->addWidget(lbl_app_6);


        appGrid->addWidget(appContainer_6, 1, 1, 1, 1);

        appContainer_7 = new QWidget(gridContainer);
        appContainer_7->setObjectName("appContainer_7");
        sizePolicy2.setHeightForWidth(appContainer_7->sizePolicy().hasHeightForWidth());
        appContainer_7->setSizePolicy(sizePolicy2);
        appContainer_7->setMinimumSize(QSize(80, 100));
        appContainer_7->setMaximumSize(QSize(80, 100));
        appContainerLayout_7 = new QVBoxLayout(appContainer_7);
        appContainerLayout_7->setSpacing(4);
        appContainerLayout_7->setObjectName("appContainerLayout_7");
        appContainerLayout_7->setContentsMargins(0, 0, 0, 0);
        DataTransferBtn = new QPushButton(appContainer_7);
        DataTransferBtn->setObjectName("DataTransferBtn");
        DataTransferBtn->setMinimumSize(QSize(80, 80));
        DataTransferBtn->setMaximumSize(QSize(80, 80));
        DataTransferBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_7->addWidget(DataTransferBtn);

        lbl_app_7 = new QLabel(appContainer_7);
        lbl_app_7->setObjectName("lbl_app_7");
        lbl_app_7->setFont(font);
        lbl_app_7->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_7->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_7->addWidget(lbl_app_7);


        appGrid->addWidget(appContainer_7, 1, 2, 1, 1);

        appContainer_8 = new QWidget(gridContainer);
        appContainer_8->setObjectName("appContainer_8");
        sizePolicy2.setHeightForWidth(appContainer_8->sizePolicy().hasHeightForWidth());
        appContainer_8->setSizePolicy(sizePolicy2);
        appContainer_8->setMinimumSize(QSize(80, 100));
        appContainer_8->setMaximumSize(QSize(80, 100));
        appContainerLayout_8 = new QVBoxLayout(appContainer_8);
        appContainerLayout_8->setSpacing(4);
        appContainerLayout_8->setObjectName("appContainerLayout_8");
        appContainerLayout_8->setContentsMargins(0, 0, 0, 0);
        CalendarBtn = new QPushButton(appContainer_8);
        CalendarBtn->setObjectName("CalendarBtn");
        CalendarBtn->setMinimumSize(QSize(80, 80));
        CalendarBtn->setMaximumSize(QSize(80, 80));
        CalendarBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_8->addWidget(CalendarBtn);

        lbl_app_8 = new QLabel(appContainer_8);
        lbl_app_8->setObjectName("lbl_app_8");
        lbl_app_8->setFont(font);
        lbl_app_8->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_8->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_8->addWidget(lbl_app_8);


        appGrid->addWidget(appContainer_8, 1, 3, 1, 1);

        appContainer_2 = new QWidget(gridContainer);
        appContainer_2->setObjectName("appContainer_2");
        sizePolicy2.setHeightForWidth(appContainer_2->sizePolicy().hasHeightForWidth());
        appContainer_2->setSizePolicy(sizePolicy2);
        appContainer_2->setMinimumSize(QSize(80, 100));
        appContainer_2->setMaximumSize(QSize(80, 100));
        appContainerLayout_2 = new QVBoxLayout(appContainer_2);
        appContainerLayout_2->setSpacing(4);
        appContainerLayout_2->setObjectName("appContainerLayout_2");
        appContainerLayout_2->setContentsMargins(0, 0, 0, 0);
        RecordBtn = new QPushButton(appContainer_2);
        RecordBtn->setObjectName("RecordBtn");
        RecordBtn->setMinimumSize(QSize(80, 80));
        RecordBtn->setMaximumSize(QSize(80, 80));
        RecordBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_2->addWidget(RecordBtn);

        lbl_app_2 = new QLabel(appContainer_2);
        lbl_app_2->setObjectName("lbl_app_2");
        lbl_app_2->setFont(font);
        lbl_app_2->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_2->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_2->addWidget(lbl_app_2);


        appGrid->addWidget(appContainer_2, 0, 1, 1, 1);

        appContainer_4 = new QWidget(gridContainer);
        appContainer_4->setObjectName("appContainer_4");
        sizePolicy2.setHeightForWidth(appContainer_4->sizePolicy().hasHeightForWidth());
        appContainer_4->setSizePolicy(sizePolicy2);
        appContainer_4->setMinimumSize(QSize(80, 100));
        appContainer_4->setMaximumSize(QSize(80, 100));
        appContainerLayout_4 = new QVBoxLayout(appContainer_4);
        appContainerLayout_4->setSpacing(4);
        appContainerLayout_4->setObjectName("appContainerLayout_4");
        appContainerLayout_4->setContentsMargins(0, 0, 0, 0);
        VideoBtn = new QPushButton(appContainer_4);
        VideoBtn->setObjectName("VideoBtn");
        VideoBtn->setMinimumSize(QSize(80, 80));
        VideoBtn->setMaximumSize(QSize(80, 80));
        VideoBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_4->addWidget(VideoBtn);

        lbl_app_4 = new QLabel(appContainer_4);
        lbl_app_4->setObjectName("lbl_app_4");
        lbl_app_4->setFont(font);
        lbl_app_4->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_4->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_4->addWidget(lbl_app_4);


        appGrid->addWidget(appContainer_4, 0, 3, 1, 1);

        appContainer_5 = new QWidget(gridContainer);
        appContainer_5->setObjectName("appContainer_5");
        sizePolicy2.setHeightForWidth(appContainer_5->sizePolicy().hasHeightForWidth());
        appContainer_5->setSizePolicy(sizePolicy2);
        appContainer_5->setMinimumSize(QSize(80, 100));
        appContainer_5->setMaximumSize(QSize(80, 100));
        appContainerLayout_5 = new QVBoxLayout(appContainer_5);
        appContainerLayout_5->setSpacing(4);
        appContainerLayout_5->setObjectName("appContainerLayout_5");
        appContainerLayout_5->setContentsMargins(0, 0, 0, 0);
        CameraBtn = new QPushButton(appContainer_5);
        CameraBtn->setObjectName("CameraBtn");
        CameraBtn->setMinimumSize(QSize(80, 80));
        CameraBtn->setMaximumSize(QSize(80, 80));
        CameraBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_5->addWidget(CameraBtn);

        lbl_app_5 = new QLabel(appContainer_5);
        lbl_app_5->setObjectName("lbl_app_5");
        lbl_app_5->setFont(font);
        lbl_app_5->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_5->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_5->addWidget(lbl_app_5);


        appGrid->addWidget(appContainer_5, 1, 0, 1, 1);

        appContainer_3 = new QWidget(gridContainer);
        appContainer_3->setObjectName("appContainer_3");
        sizePolicy2.setHeightForWidth(appContainer_3->sizePolicy().hasHeightForWidth());
        appContainer_3->setSizePolicy(sizePolicy2);
        appContainer_3->setMinimumSize(QSize(80, 100));
        appContainer_3->setMaximumSize(QSize(80, 100));
        appContainerLayout_3 = new QVBoxLayout(appContainer_3);
        appContainerLayout_3->setSpacing(4);
        appContainerLayout_3->setObjectName("appContainerLayout_3");
        appContainerLayout_3->setContentsMargins(0, 0, 0, 0);
        AlbumBtn = new QPushButton(appContainer_3);
        AlbumBtn->setObjectName("AlbumBtn");
        AlbumBtn->setMinimumSize(QSize(80, 80));
        AlbumBtn->setMaximumSize(QSize(80, 80));
        AlbumBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        appContainerLayout_3->addWidget(AlbumBtn);

        lbl_app_3 = new QLabel(appContainer_3);
        lbl_app_3->setObjectName("lbl_app_3");
        lbl_app_3->setFont(font);
        lbl_app_3->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_app_3->setProperty("appTextLabel", QVariant(true));

        appContainerLayout_3->addWidget(lbl_app_3);


        appGrid->addWidget(appContainer_3, 0, 2, 1, 1);


        rowLayout->addWidget(gridContainer);

        hSpacerRight = new QSpacerItem(20, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        rowLayout->addItem(hSpacerRight);


        contentLayout->addWidget(rowWidget);

        vSpacerBottom = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        contentLayout->addItem(vSpacerBottom);


        mainLayout->addWidget(contentArea);

        dockBar = new QWidget(Widget);
        dockBar->setObjectName("dockBar");
        QSizePolicy sizePolicy3(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Preferred);
        sizePolicy3.setHorizontalStretch(0);
        sizePolicy3.setVerticalStretch(0);
        sizePolicy3.setHeightForWidth(dockBar->sizePolicy().hasHeightForWidth());
        dockBar->setSizePolicy(sizePolicy3);
        dockBar->setMinimumSize(QSize(0, 160));
        dockBar->setMaximumSize(QSize(16777215, 160));
        dockLayout = new QHBoxLayout(dockBar);
        dockLayout->setSpacing(36);
        dockLayout->setObjectName("dockLayout");
        dockLayout->setContentsMargins(0, 8, 0, 8);
        dockLeftSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        dockLayout->addItem(dockLeftSpacer);

        dockWidget = new QWidget(dockBar);
        dockWidget->setObjectName("dockWidget");
        sizePolicy.setHeightForWidth(dockWidget->sizePolicy().hasHeightForWidth());
        dockWidget->setSizePolicy(sizePolicy);
        dockWidget->setMinimumSize(QSize(500, 128));
        dockWidget->setMaximumSize(QSize(500, 136));
        dockWidget->setAutoFillBackground(false);
        horizontalLayout = new QHBoxLayout(dockWidget);
        horizontalLayout->setSpacing(18);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(0, 4, 0, 4);
        dockContainer_1 = new QWidget(dockWidget);
        dockContainer_1->setObjectName("dockContainer_1");
        sizePolicy2.setHeightForWidth(dockContainer_1->sizePolicy().hasHeightForWidth());
        dockContainer_1->setSizePolicy(sizePolicy2);
        dockContainer_1->setMinimumSize(QSize(80, 100));
        dockContainer_1->setMaximumSize(QSize(80, 100));
        dockContainerLayout_1 = new QVBoxLayout(dockContainer_1);
        dockContainerLayout_1->setSpacing(4);
        dockContainerLayout_1->setObjectName("dockContainerLayout_1");
        dockContainerLayout_1->setContentsMargins(0, 0, 0, 0);
        SettingBtn = new QPushButton(dockContainer_1);
        SettingBtn->setObjectName("SettingBtn");
        SettingBtn->setMinimumSize(QSize(80, 80));
        SettingBtn->setMaximumSize(QSize(80, 80));
        SettingBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        dockContainerLayout_1->addWidget(SettingBtn);

        lbl_dock_1 = new QLabel(dockContainer_1);
        lbl_dock_1->setObjectName("lbl_dock_1");
        lbl_dock_1->setFont(font);
        lbl_dock_1->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_dock_1->setProperty("appTextLabel", QVariant(true));

        dockContainerLayout_1->addWidget(lbl_dock_1);


        horizontalLayout->addWidget(dockContainer_1);

        dockContainer_2 = new QWidget(dockWidget);
        dockContainer_2->setObjectName("dockContainer_2");
        sizePolicy2.setHeightForWidth(dockContainer_2->sizePolicy().hasHeightForWidth());
        dockContainer_2->setSizePolicy(sizePolicy2);
        dockContainer_2->setMinimumSize(QSize(80, 100));
        dockContainer_2->setMaximumSize(QSize(80, 100));
        dockContainerLayout_2 = new QVBoxLayout(dockContainer_2);
        dockContainerLayout_2->setSpacing(4);
        dockContainerLayout_2->setObjectName("dockContainerLayout_2");
        dockContainerLayout_2->setContentsMargins(0, 0, 0, 0);
        NoteBtn = new QPushButton(dockContainer_2);
        NoteBtn->setObjectName("NoteBtn");
        NoteBtn->setMinimumSize(QSize(80, 80));
        NoteBtn->setMaximumSize(QSize(80, 80));
        NoteBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        dockContainerLayout_2->addWidget(NoteBtn);

        lbl_dock_2 = new QLabel(dockContainer_2);
        lbl_dock_2->setObjectName("lbl_dock_2");
        lbl_dock_2->setFont(font);
        lbl_dock_2->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_dock_2->setProperty("appTextLabel", QVariant(true));

        dockContainerLayout_2->addWidget(lbl_dock_2);


        horizontalLayout->addWidget(dockContainer_2);

        dockContainer_3 = new QWidget(dockWidget);
        dockContainer_3->setObjectName("dockContainer_3");
        sizePolicy2.setHeightForWidth(dockContainer_3->sizePolicy().hasHeightForWidth());
        dockContainer_3->setSizePolicy(sizePolicy2);
        dockContainer_3->setMinimumSize(QSize(80, 100));
        dockContainer_3->setMaximumSize(QSize(80, 100));
        dockContainerLayout_3 = new QVBoxLayout(dockContainer_3);
        dockContainerLayout_3->setSpacing(4);
        dockContainerLayout_3->setObjectName("dockContainerLayout_3");
        dockContainerLayout_3->setContentsMargins(0, 0, 0, 0);
        SensorBtn = new QPushButton(dockContainer_3);
        SensorBtn->setObjectName("SensorBtn");
        SensorBtn->setMinimumSize(QSize(80, 80));
        SensorBtn->setMaximumSize(QSize(80, 80));
        SensorBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        dockContainerLayout_3->addWidget(SensorBtn);

        lbl_dock_3 = new QLabel(dockContainer_3);
        lbl_dock_3->setObjectName("lbl_dock_3");
        lbl_dock_3->setFont(font);
        lbl_dock_3->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_dock_3->setProperty("appTextLabel", QVariant(true));

        dockContainerLayout_3->addWidget(lbl_dock_3);


        horizontalLayout->addWidget(dockContainer_3);

        dockContainer_4 = new QWidget(dockWidget);
        dockContainer_4->setObjectName("dockContainer_4");
        sizePolicy2.setHeightForWidth(dockContainer_4->sizePolicy().hasHeightForWidth());
        dockContainer_4->setSizePolicy(sizePolicy2);
        dockContainer_4->setMinimumSize(QSize(80, 100));
        dockContainer_4->setMaximumSize(QSize(80, 100));
        dockContainerLayout_4 = new QVBoxLayout(dockContainer_4);
        dockContainerLayout_4->setSpacing(4);
        dockContainerLayout_4->setObjectName("dockContainerLayout_4");
        dockContainerLayout_4->setContentsMargins(0, 0, 0, 0);
        CtrlBtn = new QPushButton(dockContainer_4);
        CtrlBtn->setObjectName("CtrlBtn");
        CtrlBtn->setMinimumSize(QSize(80, 80));
        CtrlBtn->setMaximumSize(QSize(80, 80));
        CtrlBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        dockContainerLayout_4->addWidget(CtrlBtn);

        lbl_dock_4 = new QLabel(dockContainer_4);
        lbl_dock_4->setObjectName("lbl_dock_4");
        lbl_dock_4->setFont(font);
        lbl_dock_4->setAlignment(Qt::AlignmentFlag::AlignCenter);
        lbl_dock_4->setProperty("appTextLabel", QVariant(true));

        dockContainerLayout_4->addWidget(lbl_dock_4);


        horizontalLayout->addWidget(dockContainer_4);


        dockLayout->addWidget(dockWidget);

        dockRightSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        dockLayout->addItem(dockRightSpacer);


        mainLayout->addWidget(dockBar);


        retranslateUi(Widget);

        QMetaObject::connectSlotsByName(Widget);
    } // setupUi

    void retranslateUi(QWidget *Widget)
    {
        Widget->setWindowTitle(QCoreApplication::translate("Widget", "Widget", nullptr));
        timeLabel->setText(QCoreApplication::translate("Widget", "yyyy-MM-dd dddd HH:mm:ss", nullptr));
        statusLabel->setText(QString());
        MusicBtn->setText(QString());
        lbl_app_1->setText(QCoreApplication::translate("Widget", "\351\237\263\344\271\220", nullptr));
        MonitorBtn->setText(QString());
        lbl_app_6->setText(QCoreApplication::translate("Widget", "\347\233\221\346\216\247", nullptr));
        DataTransferBtn->setText(QString());
        lbl_app_7->setText(QCoreApplication::translate("Widget", "\346\225\260\346\215\256\350\277\201\347\247\273", nullptr));
        CalendarBtn->setText(QString());
        lbl_app_8->setText(QCoreApplication::translate("Widget", "\346\217\220\351\206\222", nullptr));
        RecordBtn->setText(QString());
        lbl_app_2->setText(QCoreApplication::translate("Widget", "\345\275\225\351\237\263", nullptr));
        VideoBtn->setText(QString());
        lbl_app_4->setText(QCoreApplication::translate("Widget", "\346\222\255\346\224\276\345\231\250", nullptr));
        CameraBtn->setText(QString());
        lbl_app_5->setText(QCoreApplication::translate("Widget", "\347\233\270\346\234\272", nullptr));
        AlbumBtn->setText(QString());
        lbl_app_3->setText(QCoreApplication::translate("Widget", "\345\233\276\345\272\223", nullptr));
        SettingBtn->setText(QString());
        lbl_dock_1->setText(QCoreApplication::translate("Widget", "\350\256\276\347\275\256", nullptr));
        NoteBtn->setText(QString());
        lbl_dock_2->setText(QCoreApplication::translate("Widget", "\350\256\260\344\272\213\346\234\254", nullptr));
        SensorBtn->setText(QString());
        lbl_dock_3->setText(QCoreApplication::translate("Widget", "\344\274\240\346\204\237\345\231\250", nullptr));
        CtrlBtn->setText(QString());
        lbl_dock_4->setText(QCoreApplication::translate("Widget", "\346\216\247\345\210\266", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Widget: public Ui_Widget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIDGET_H
