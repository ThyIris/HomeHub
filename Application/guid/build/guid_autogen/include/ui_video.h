/********************************************************************************
** Form generated from reading UI file 'video.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_VIDEO_H
#define UI_VIDEO_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Video
{
public:
    QHBoxLayout *rootLayout;
    QWidget *leftPanel;
    QVBoxLayout *leftPanelLayout;
    QHBoxLayout *topBarLayout;
    QPushButton *backButton;
    QSpacerItem *topSpacer;
    QWidget *videoArea;
    QSlider *progressSlider;
    QHBoxLayout *controlsLayout;
    QLabel *timeLabel;
    QSpacerItem *horizontalSpacer;
    QPushButton *prevBtn;
    QPushButton *playBtn;
    QPushButton *nextBtn;
    QSpacerItem *ctrlRightSpacer;
    QLabel *timeLabel_2;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QLabel *sideTitleLabel;
    QListWidget *videoList;

    void setupUi(QDialog *Video)
    {
        if (Video->objectName().isEmpty())
            Video->setObjectName("Video");
        Video->resize(1024, 600);
        Video->setMinimumSize(QSize(1024, 600));
        Video->setMaximumSize(QSize(1024, 600));
        Video->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223\346\267\261\350\211\262\344\270\273\351\242\230 ================= */\n"
"QDialog#Video {\n"
"    background-color: #1A1A1A;\n"
"}\n"
"\n"
"QWidget#leftPanel {\n"
"    background-color: #1A1A1A;\n"
"}\n"
"\n"
"QWidget#videoArea {\n"
"    background-color: #000000;\n"
"    border-radius: 8px;\n"
"}\n"
"\n"
"QFrame#sideBar {\n"
"    background-color: #252525;\n"
"    border-left: 1px solid #333333;\n"
"}\n"
"\n"
"/* ================= \350\277\224\345\233\236 ================= */\n"
"QPushButton#backButton {\n"
"    color: #FFFFFF;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 8px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover{\n"
"    color: rgb(240, 240, 240);\n"
"}\n"
"/* ================= \344\276\247\346\240\217\346\240\207\351\242\230 ================= */\n"
"QLabel#sideTitleLabel {\n"
"    color: #FFFFFF;\n"
"    font-size: 18px;\n"
"    font-weight: bold;\n"
" "
                        "   background: transparent;\n"
"    padding: 8px;\n"
"}\n"
"\n"
"/* ================= \350\247\206\351\242\221\345\210\227\350\241\250 ================= */\n"
"QListWidget#videoList {\n"
"    background: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    color: #E0E0E0;\n"
"    font-size: 14px;\n"
"}\n"
"QListWidget#videoList::item {\n"
"    height: 64px;\n"
"    padding:4px;\n"
"    padding-left: 10px;\n"
"    border-radius: 8px;\n"
"    margin: 2px 4px;\n"
"}\n"
"QListWidget#videoList::item:hover {\n"
"    padding-left: 8px;\n"
"    background-color: rgb(48, 48, 48);\n"
"}\n"
"QListWidget#videoList::item:selected {\n"
"    background-color: rgb(64, 64, 64);\n"
"    color: #FFFFFF;\n"
"}\n"
"\n"
"/* ================= \350\277\233\345\272\246\346\235\241 ================= */\n"
"QSlider#progressSlider {\n"
"    min-height: 20px;\n"
"}\n"
"QSlider#progressSlider::groove:horizontal {\n"
"    height: 6px;\n"
"    background: #3A3A3A;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider#progressSlider::sub"
                        "-page:horizontal {\n"
"    background: #3B82F6;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider#progressSlider::add-page:horizontal {\n"
"    background: #3A3A3A;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider#progressSlider::handle:horizontal {\n"
"    width: 12px;\n"
"    height: 14px;\n"
"    margin: -5px 0;\n"
"    border-radius: 8px;\n"
"    background: #FFFFFF;\n"
"    border: 2px solid #3B82F6;\n"
"}\n"
"\n"
"/* ================= \344\270\212\344\270\200\351\203\250 / \344\270\213\344\270\200\351\203\250 ================= */\n"
"QPushButton#prevBtn,\n"
"QPushButton#nextBtn {\n"
"    border: none;\n"
"    background: transparent;\n"
"    min-width: 56px;\n"
"    max-width: 56px;\n"
"    min-height: 56px;\n"
"    max-height: 56px;\n"
"    border-radius: 28px;\n"
"}\n"
"QPushButton#prevBtn { image: url(:/pics/Icons/pics/Icons/btn_previous.png); }\n"
"QPushButton#nextBtn { image: url(:/pics/Icons/pics/Icons/btn_next.png); }\n"
"\n"
"/* ================= \346\222\255\346\224\276 / \346\232\202\345\201\234\357\274"
                        "\210checkable\357\274\211 ================= */\n"
"QPushButton#playBtn {\n"
"    border: none;\n"
"    background: transparent;\n"
"    min-width: 64px;\n"
"    max-width: 64px;\n"
"    min-height: 64px;\n"
"    max-height: 64px;\n"
"    border-radius: 32px;\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_play_icon.png);\n"
"}\n"
"QPushButton#playBtn:checked {\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_pause_icon.png);\n"
"}\n"
"\n"
"/* ================= \346\273\232\345\212\250\346\235\241 ================= */\n"
"QScrollBar:vertical {\n"
"    background: transparent;\n"
"    width: 6px;\n"
"    margin: 0;\n"
"}\n"
"QScrollBar::handle:vertical {\n"
"    background: #555555;\n"
"    border-radius: 3px;\n"
"    min-height: 30px;\n"
"}\n"
"QScrollBar::handle:vertical:hover { background: #777777; }\n"
"QScrollBar::add-line:vertical,\n"
"QScrollBar::sub-line:vertical { height: 0; }\n"
"QScrollBar::add-page:vertical,\n"
"QScrollBar::sub-page:vertical { background: transparent; }\n"
"\n"
"/* ====="
                        "============ \346\227\266\351\227\264\346\240\207\347\255\276 ================= */\n"
"QLabel#timeLabel,QLabel#timeLabel_2 {\n"
"    color: #E0E0E0;\n"
"    font-size: 18px;\n"
"    font-family: \"Consolas\", \"Courier New\", monospace;\n"
"    background: transparent;\n"
"    min-width: 96px;\n"
"}"));
        rootLayout = new QHBoxLayout(Video);
        rootLayout->setSpacing(0);
        rootLayout->setObjectName("rootLayout");
        rootLayout->setContentsMargins(0, 0, 0, 0);
        leftPanel = new QWidget(Video);
        leftPanel->setObjectName("leftPanel");
        leftPanelLayout = new QVBoxLayout(leftPanel);
        leftPanelLayout->setSpacing(12);
        leftPanelLayout->setObjectName("leftPanelLayout");
        leftPanelLayout->setContentsMargins(16, 12, 16, 16);
        topBarLayout = new QHBoxLayout();
        topBarLayout->setSpacing(12);
        topBarLayout->setObjectName("topBarLayout");
        backButton = new QPushButton(leftPanel);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 40));
        backButton->setMaximumSize(QSize(80, 40));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        topBarLayout->addWidget(backButton);

        topSpacer = new QSpacerItem(535, 37, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(topSpacer);


        leftPanelLayout->addLayout(topBarLayout);

        videoArea = new QWidget(leftPanel);
        videoArea->setObjectName("videoArea");
        QSizePolicy sizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(videoArea->sizePolicy().hasHeightForWidth());
        videoArea->setSizePolicy(sizePolicy);

        leftPanelLayout->addWidget(videoArea);

        progressSlider = new QSlider(leftPanel);
        progressSlider->setObjectName("progressSlider");
        progressSlider->setMinimum(0);
        progressSlider->setMaximum(60);
        progressSlider->setValue(0);
        progressSlider->setOrientation(Qt::Orientation::Horizontal);

        leftPanelLayout->addWidget(progressSlider);

        controlsLayout = new QHBoxLayout();
        controlsLayout->setSpacing(32);
        controlsLayout->setObjectName("controlsLayout");
        timeLabel = new QLabel(leftPanel);
        timeLabel->setObjectName("timeLabel");
        timeLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        controlsLayout->addWidget(timeLabel);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        controlsLayout->addItem(horizontalSpacer);

        prevBtn = new QPushButton(leftPanel);
        prevBtn->setObjectName("prevBtn");
        prevBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        controlsLayout->addWidget(prevBtn);

        playBtn = new QPushButton(leftPanel);
        playBtn->setObjectName("playBtn");
        playBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        playBtn->setCheckable(true);

        controlsLayout->addWidget(playBtn);

        nextBtn = new QPushButton(leftPanel);
        nextBtn->setObjectName("nextBtn");
        nextBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        controlsLayout->addWidget(nextBtn);

        ctrlRightSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        controlsLayout->addItem(ctrlRightSpacer);

        timeLabel_2 = new QLabel(leftPanel);
        timeLabel_2->setObjectName("timeLabel_2");

        controlsLayout->addWidget(timeLabel_2);


        leftPanelLayout->addLayout(controlsLayout);


        rootLayout->addWidget(leftPanel);

        sideBar = new QFrame(Video);
        sideBar->setObjectName("sideBar");
        sideBar->setMinimumSize(QSize(240, 0));
        sideBar->setMaximumSize(QSize(240, 16777215));
        sideBar->setFrameShape(QFrame::Shape::NoFrame);
        sideBarLayout = new QVBoxLayout(sideBar);
        sideBarLayout->setSpacing(8);
        sideBarLayout->setObjectName("sideBarLayout");
        sideBarLayout->setContentsMargins(8, 16, 8, 16);
        sideTitleLabel = new QLabel(sideBar);
        sideTitleLabel->setObjectName("sideTitleLabel");

        sideBarLayout->addWidget(sideTitleLabel);

        videoList = new QListWidget(sideBar);
        videoList->setObjectName("videoList");
        videoList->setFrameShape(QFrame::Shape::NoFrame);
        videoList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAsNeeded);
        videoList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        videoList->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection);
        videoList->setIconSize(QSize(56, 56));
        videoList->setTextElideMode(Qt::TextElideMode::ElideRight);
        videoList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        videoList->setViewMode(QListView::ViewMode::ListMode);
        videoList->setUniformItemSizes(true);
        videoList->setWordWrap(false);

        sideBarLayout->addWidget(videoList);


        rootLayout->addWidget(sideBar);


        retranslateUi(Video);

        QMetaObject::connectSlotsByName(Video);
    } // setupUi

    void retranslateUi(QDialog *Video)
    {
        Video->setWindowTitle(QCoreApplication::translate("Video", "\350\247\206\351\242\221", nullptr));
        backButton->setText(QCoreApplication::translate("Video", "\350\277\224\345\233\236", nullptr));
        timeLabel->setText(QCoreApplication::translate("Video", "00:00:00", nullptr));
        prevBtn->setText(QString());
        playBtn->setText(QString());
        nextBtn->setText(QString());
        timeLabel_2->setText(QString());
        sideTitleLabel->setText(QCoreApplication::translate("Video", "\350\247\206\351\242\221\345\210\227\350\241\250", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Video: public Ui_Video {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_VIDEO_H
