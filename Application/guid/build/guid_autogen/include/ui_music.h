/********************************************************************************
** Form generated from reading UI file 'music.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MUSIC_H
#define UI_MUSIC_H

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

QT_BEGIN_NAMESPACE

class Ui_Music
{
public:
    QVBoxLayout *verticalLayout_2;
    QVBoxLayout *verticalLayout;
    QHBoxLayout *topBarLayout;
    QPushButton *backButton;
    QSpacerItem *horizontalSpacer;
    QLabel *titleLabel;
    QSpacerItem *topSpacer;
    QPushButton *backButton_2;
    QListWidget *musicList;
    QHBoxLayout *progressLayout;
    QLabel *timeLabel;
    QSlider *progressSlider;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *ctrlLeftSpacer;
    QPushButton *prevBtn;
    QPushButton *playPauseBtn;
    QPushButton *nextBtn;
    QSpacerItem *ctrlRightSpacer;

    void setupUi(QDialog *Music)
    {
        if (Music->objectName().isEmpty())
            Music->setObjectName("Music");
        Music->resize(1024, 600);
        Music->setMinimumSize(QSize(1024, 600));
        Music->setMaximumSize(QSize(1024, 600));
        Music->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#Music {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"QFrame#frame {\n"
"    background-color: rgb(48, 48, 48);\n"
"}\n"
"\n"
"/* ================= \351\241\266\351\203\250\350\277\224\345\233\236\357\274\210\351\200\217\346\230\216\350\203\214\346\231\257\357\274\211 ================= */\n"
"QPushButton#backButton {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 2px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton_2 {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 2px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed { color: rgb(100, 100, 100);}\n"
"\n"
"QLabel#titleLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
" "
                        "   color: #1E2A38;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \351\237\263\344\271\220\345\210\227\350\241\250\357\274\210\345\233\276\346\240\207\346\250\241\345\274\217\357\274\211 ================= */\n"
"QListWidget#musicList {\n"
"    background: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    color: #1E2A38;\n"
"    font-size: 12px;\n"
"}\n"
"QListWidget#musicList::item {\n"
"    border-radius: 12px;\n"
"    padding: 8px;\n"
"    min-width: 96px;\n"
"    max-width: 96px;\n"
"    min-height: 96px;\n"
"    max-height: 96px;\n"
"}\n"
"QListWidget#musicList::item:hover {\n"
"    background-color: rgb(220, 220, 220)\n"
"}\n"
"QListWidget#musicList::item:selected {\n"
"    background-color: rgb(200, 200, 200);\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \346\227\266\351\227\264\346\240\207\347\255\276 ================= */\n"
"QLabel#timeLabel {\n"
"    font-size: 14px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"    min-width: 90px;\n"
""
                        "}\n"
"\n"
"/* ================= \350\277\233\345\272\246\346\235\241 ================= */\n"
"QSlider#progressSlider {\n"
"    min-height: 16px;\n"
"}\n"
"QSlider#progressSlider::groove:horizontal {\n"
"    height: 6px;\n"
"    background: #E4E7EC;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider#progressSlider::sub-page:horizontal {\n"
"    background: #3B82F6;\n"
"    border-radius: 2px;\n"
"}\n"
"QSlider#progressSlider::add-page:horizontal {\n"
"    background: #E4E7EC;\n"
"    border-radius: 2px;\n"
"}\n"
"QSlider#progressSlider::handle:horizontal {\n"
"    width: 10px;\n"
"    height: 12px;\n"
"    margin: -4px 0;\n"
"    border-radius: 7px;\n"
"    background: #FFFFFF;\n"
"    border: 2px solid #3B82F6;\n"
"}\n"
"QSlider#progressSlider::sub-page:horizontal:disabled { background: #C7D3E6; }\n"
"QSlider#progressSlider::handle:horizontal:disabled {\n"
"    border: 2px solid #C7D3E6;\n"
"}\n"
"\n"
"/* ================= \344\270\212\344\270\200\351\246\226 / \344\270\213\344\270\200\351\246\226 ================="
                        " */\n"
"\n"
"QPushButton#prevBtn,\n"
"QPushButton#nextBtn {\n"
"    border: none;\n"
"    border-radius: 24px;\n"
"    color: #1E2A38;\n"
"    font-size: 20px;\n"
"    min-width: 48px;\n"
"    max-width: 48px;\n"
"    min-height: 48px;\n"
"    max-height: 48px;\n"
"}\n"
"\n"
"QPushButton#prevBtn {\n"
"    image: url(:/pics/Icons/pics/Icons/btn_previous.png);\n"
"}\n"
"QPushButton#nextBtn {\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_next_icon.png);\n"
"}\n"
"\n"
"/* ================= \346\222\255\346\224\276 / \346\232\202\345\201\234 ================= */\n"
"QPushButton#playPauseBtn {\n"
"    border-image: url(:/pics/Icons/pics/Icons/videoplayer_play_icon.png);\n"
"    image:none;\n"
"    border: none;\n"
"    border-radius: 32px;\n"
"    color: #FFFFFF;\n"
"    font-size: 22px;\n"
"    font-weight: bold;\n"
"    min-width: 64px;\n"
"    max-width: 64px;\n"
"    min-height: 64px;\n"
"    max-height: 64px;\n"
"}\n"
"\n"
"QPushButton#playPauseBtn:checked {\n"
"    border-image:none;\n"
"    image: ur"
                        "l(:/pics/Icons/pics/Icons/btn_pause.png);\n"
"}\n"
"\n"
"/* ================= \346\273\232\345\212\250\346\235\241 ================= */\n"
"QScrollBar:vertical {\n"
"    background: transparent;\n"
"    width: 6px;\n"
"    margin: 0;\n"
"}\n"
"QScrollBar::handle:vertical {\n"
"    background: #D0D5DD;\n"
"    border-radius: 3px;\n"
"    min-height: 30px;\n"
"}\n"
"QScrollBar::handle:vertical:hover { background: #B8C4D0; }\n"
"QScrollBar::add-line:vertical,\n"
"QScrollBar::sub-line:vertical { height: 0; }\n"
"QScrollBar::add-page:vertical,\n"
"QScrollBar::sub-page:vertical { background: transparent; }\n"
""));
        verticalLayout_2 = new QVBoxLayout(Music);
        verticalLayout_2->setSpacing(0);
        verticalLayout_2->setObjectName("verticalLayout_2");
        verticalLayout_2->setContentsMargins(0, 0, 0, 0);
        verticalLayout = new QVBoxLayout();
        verticalLayout->setSpacing(8);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(8, 12, 0, 4);
        topBarLayout = new QHBoxLayout();
        topBarLayout->setSpacing(12);
        topBarLayout->setObjectName("topBarLayout");
        topBarLayout->setContentsMargins(-1, -1, 16, -1);
        backButton = new QPushButton(Music);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 40));
        backButton->setMaximumSize(QSize(80, 40));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon_black.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(18, 18));

        topBarLayout->addWidget(backButton);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(horizontalSpacer);

        titleLabel = new QLabel(Music);
        titleLabel->setObjectName("titleLabel");

        topBarLayout->addWidget(titleLabel);

        topSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(topSpacer);

        backButton_2 = new QPushButton(Music);
        backButton_2->setObjectName("backButton_2");
        backButton_2->setMinimumSize(QSize(80, 40));
        backButton_2->setMaximumSize(QSize(80, 40));
        backButton_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        backButton_2->setIconSize(QSize(18, 18));

        topBarLayout->addWidget(backButton_2);


        verticalLayout->addLayout(topBarLayout);

        musicList = new QListWidget(Music);
        musicList->setObjectName("musicList");
        musicList->setFrameShape(QFrame::Shape::NoFrame);
        musicList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAsNeeded);
        musicList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        musicList->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection);
        musicList->setIconSize(QSize(60, 60));
        musicList->setTextElideMode(Qt::TextElideMode::ElideRight);
        musicList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        musicList->setMovement(QListView::Movement::Static);
        musicList->setFlow(QListView::Flow::LeftToRight);
        musicList->setResizeMode(QListView::ResizeMode::Adjust);
        musicList->setSpacing(0);
        musicList->setGridSize(QSize(126, 140));
        musicList->setViewMode(QListView::ViewMode::IconMode);
        musicList->setUniformItemSizes(true);
        musicList->setWordWrap(true);
        musicList->setProperty("wrapping", QVariant(true));

        verticalLayout->addWidget(musicList);

        progressLayout = new QHBoxLayout();
        progressLayout->setSpacing(12);
        progressLayout->setObjectName("progressLayout");
        progressLayout->setContentsMargins(-1, -1, 16, -1);
        timeLabel = new QLabel(Music);
        timeLabel->setObjectName("timeLabel");
        timeLabel->setAlignment(Qt::AlignmentFlag::AlignLeft|Qt::AlignmentFlag::AlignVCenter);

        progressLayout->addWidget(timeLabel);

        progressSlider = new QSlider(Music);
        progressSlider->setObjectName("progressSlider");
        progressSlider->setMinimum(0);
        progressSlider->setMaximum(60);
        progressSlider->setValue(0);
        progressSlider->setOrientation(Qt::Orientation::Horizontal);

        progressLayout->addWidget(progressSlider);


        verticalLayout->addLayout(progressLayout);


        verticalLayout_2->addLayout(verticalLayout);

        frame = new QFrame(Music);
        frame->setObjectName("frame");
        frame->setMinimumSize(QSize(0, 20));
        frame->setFrameShape(QFrame::Shape::StyledPanel);
        frame->setFrameShadow(QFrame::Shadow::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setSpacing(48);
        horizontalLayout->setObjectName("horizontalLayout");
        ctrlLeftSpacer = new QSpacerItem(326, 3, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(ctrlLeftSpacer);

        prevBtn = new QPushButton(frame);
        prevBtn->setObjectName("prevBtn");
        prevBtn->setMinimumSize(QSize(48, 48));
        prevBtn->setMaximumSize(QSize(48, 48));
        prevBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        horizontalLayout->addWidget(prevBtn);

        playPauseBtn = new QPushButton(frame);
        playPauseBtn->setObjectName("playPauseBtn");
        playPauseBtn->setMinimumSize(QSize(64, 64));
        playPauseBtn->setMaximumSize(QSize(64, 64));
        playPauseBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        playPauseBtn->setCheckable(true);
        playPauseBtn->setChecked(false);

        horizontalLayout->addWidget(playPauseBtn);

        nextBtn = new QPushButton(frame);
        nextBtn->setObjectName("nextBtn");
        nextBtn->setMinimumSize(QSize(48, 48));
        nextBtn->setMaximumSize(QSize(48, 48));
        nextBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        horizontalLayout->addWidget(nextBtn);

        ctrlRightSpacer = new QSpacerItem(326, 3, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(ctrlRightSpacer);


        verticalLayout_2->addWidget(frame);


        retranslateUi(Music);

        QMetaObject::connectSlotsByName(Music);
    } // setupUi

    void retranslateUi(QDialog *Music)
    {
        Music->setWindowTitle(QCoreApplication::translate("Music", "\351\237\263\344\271\220", nullptr));
        backButton->setText(QCoreApplication::translate("Music", "\350\277\224\345\233\236", nullptr));
        titleLabel->setText(QCoreApplication::translate("Music", "\351\237\263 \344\271\220", nullptr));
        backButton_2->setText(QString());
        timeLabel->setText(QCoreApplication::translate("Music", "00:00 / 01:00", nullptr));
        prevBtn->setText(QString());
        playPauseBtn->setText(QString());
        nextBtn->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Music: public Ui_Music {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MUSIC_H
