/********************************************************************************
** Form generated from reading UI file 'record.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_RECORD_H
#define UI_RECORD_H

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

class Ui_Record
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
    QListWidget *recordList;
    QHBoxLayout *progressLayout;
    QLabel *timeLabel;
    QSlider *progressSlider;
    QFrame *frame;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *leftSpacer;
    QLabel *durationLabel;
    QSpacerItem *midSpacer_1;
    QPushButton *startStopBtn;
    QSpacerItem *midSpacer_2;
    QPushButton *pauseResumeBtn;
    QSpacerItem *horizontalSpacer_2;
    QLabel *durationLabel_2;
    QSpacerItem *rightSpacer;

    void setupUi(QDialog *Record)
    {
        if (Record->objectName().isEmpty())
            Record->setObjectName("Record");
        Record->resize(1024, 600);
        Record->setMinimumSize(QSize(1024, 600));
        Record->setMaximumSize(QSize(1024, 600));
        Record->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#Record {\n"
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
"QPushButton#backButton:hover    { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed  { color: rgb(100, 100, 100); }\n"
"\n"
"QLabel#titleLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;"
                        "\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \345\275\225\351\237\263\345\210\227\350\241\250\357\274\210\345\233\276\346\240\207\346\250\241\345\274\217\357\274\211 ================= */\n"
"QListWidget#recordList {\n"
"    background: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    color: #1E2A38;\n"
"    font-size: 12px;\n"
"}\n"
"QListWidget#recordList::item {\n"
"    border-radius: 12px;\n"
"    padding: 8px;\n"
"    min-width: 96px;\n"
"    max-width: 96px;\n"
"    min-height: 96px;\n"
"    max-height: 96px;\n"
"}\n"
"QListWidget#recordList::item:hover {\n"
"    background-color: rgb(220, 220, 220);\n"
"}\n"
"QListWidget#recordList::item:selected {\n"
"    background-color: rgb(200, 200, 200);\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \345\275\225\351\237\263\346\227\266\351\225\277\346\240\207\347\255\276 ================= */\n"
"QLabel#durationLabel, QLabel#durationLabel_2 {\n"
"    color: #E0E0E0;\n"
"    font-size: 20"
                        "px;\n"
"    font-weight: bold;\n"
"    font-family: \"Consolas\", \"Courier New\", monospace;\n"
"    background: transparent;\n"
"    min-width: 100px;\n"
"}\n"
"\n"
"/* ================= \346\222\255\346\224\276\346\227\266\351\227\264\346\240\207\347\255\276 ================= */\n"
"QLabel#timeLabel {\n"
"    font-size: 14px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"    min-width: 90px;\n"
"}\n"
"\n"
"/* ================= \346\222\255\346\224\276\350\277\233\345\272\246\346\235\241 ================= */\n"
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
"  "
                        "  height: 12px;\n"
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
"/* ================= \345\274\200\345\247\213 / \345\201\234\346\255\242\343\200\201\346\232\202\345\201\234 / \346\201\242\345\244\215 ================= */\n"
"QPushButton#startStopBtn {\n"
"    border: none;\n"
"    background: transparent;\n"
"    image: url(:/pics/Icons/pics/Icons/record_start.png);\n"
"}\n"
"\n"
"QPushButton#startStopBtn:checked {\n"
"    border: none;\n"
"    background: transparent;\n"
"    image: url(:/pics/Icons/pics/Icons/record_stop.png);\n"
"}\n"
"\n"
"QPushButton#pauseResumeBtn {\n"
"    border: none;\n"
"    background: transparent;\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_pause_icon.png)\n"
"}\n"
"\n"
"QPushButton#pauseResumeBtn:checked {\n"
" "
                        "   border: none;\n"
"    background: transparent;\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_play_icon.png)\n"
"}\n"
"\n"
"QPushButton#pauseResumeBtn:disabled {\n"
"    border: none;\n"
"    background: transparent;\n"
"    image: url(:/pics/Icons/pics/Icons/videoplayer_pause_disabled_icon.png)\n"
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
        verticalLayout_2 = new QVBoxLayout(Record);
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
        backButton = new QPushButton(Record);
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

        titleLabel = new QLabel(Record);
        titleLabel->setObjectName("titleLabel");

        topBarLayout->addWidget(titleLabel);

        topSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(topSpacer);

        backButton_2 = new QPushButton(Record);
        backButton_2->setObjectName("backButton_2");
        backButton_2->setMinimumSize(QSize(80, 40));
        backButton_2->setMaximumSize(QSize(80, 40));
        backButton_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        backButton_2->setIconSize(QSize(18, 18));

        topBarLayout->addWidget(backButton_2);


        verticalLayout->addLayout(topBarLayout);

        recordList = new QListWidget(Record);
        recordList->setObjectName("recordList");
        recordList->setFrameShape(QFrame::Shape::NoFrame);
        recordList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAsNeeded);
        recordList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        recordList->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection);
        recordList->setIconSize(QSize(60, 60));
        recordList->setTextElideMode(Qt::TextElideMode::ElideRight);
        recordList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        recordList->setMovement(QListView::Movement::Static);
        recordList->setFlow(QListView::Flow::LeftToRight);
        recordList->setResizeMode(QListView::ResizeMode::Adjust);
        recordList->setSpacing(0);
        recordList->setGridSize(QSize(126, 140));
        recordList->setViewMode(QListView::ViewMode::IconMode);
        recordList->setUniformItemSizes(true);
        recordList->setWordWrap(true);
        recordList->setProperty("wrapping", QVariant(true));

        verticalLayout->addWidget(recordList);

        progressLayout = new QHBoxLayout();
        progressLayout->setSpacing(12);
        progressLayout->setObjectName("progressLayout");
        progressLayout->setContentsMargins(-1, -1, 16, -1);
        timeLabel = new QLabel(Record);
        timeLabel->setObjectName("timeLabel");
        timeLabel->setAlignment(Qt::AlignmentFlag::AlignLeft|Qt::AlignmentFlag::AlignVCenter);

        progressLayout->addWidget(timeLabel);

        progressSlider = new QSlider(Record);
        progressSlider->setObjectName("progressSlider");
        progressSlider->setMinimum(0);
        progressSlider->setMaximum(60);
        progressSlider->setValue(0);
        progressSlider->setOrientation(Qt::Orientation::Horizontal);

        progressLayout->addWidget(progressSlider);


        verticalLayout->addLayout(progressLayout);


        verticalLayout_2->addLayout(verticalLayout);

        frame = new QFrame(Record);
        frame->setObjectName("frame");
        frame->setMinimumSize(QSize(0, 100));
        frame->setFrameShape(QFrame::Shape::StyledPanel);
        frame->setFrameShadow(QFrame::Shadow::Raised);
        horizontalLayout = new QHBoxLayout(frame);
        horizontalLayout->setSpacing(16);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(24, 8, 24, 8);
        leftSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(leftSpacer);

        durationLabel = new QLabel(frame);
        durationLabel->setObjectName("durationLabel");
        durationLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        horizontalLayout->addWidget(durationLabel);

        midSpacer_1 = new QSpacerItem(32, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(midSpacer_1);

        startStopBtn = new QPushButton(frame);
        startStopBtn->setObjectName("startStopBtn");
        startStopBtn->setMinimumSize(QSize(64, 64));
        startStopBtn->setMaximumSize(QSize(64, 64));
        startStopBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        startStopBtn->setIconSize(QSize(64, 64));
        startStopBtn->setCheckable(true);

        horizontalLayout->addWidget(startStopBtn);

        midSpacer_2 = new QSpacerItem(32, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(midSpacer_2);

        pauseResumeBtn = new QPushButton(frame);
        pauseResumeBtn->setObjectName("pauseResumeBtn");
        pauseResumeBtn->setEnabled(false);
        QSizePolicy sizePolicy(QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(36);
        sizePolicy.setHeightForWidth(pauseResumeBtn->sizePolicy().hasHeightForWidth());
        pauseResumeBtn->setSizePolicy(sizePolicy);
        pauseResumeBtn->setMinimumSize(QSize(48, 48));
        pauseResumeBtn->setMaximumSize(QSize(48, 48));
        pauseResumeBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        pauseResumeBtn->setCheckable(true);

        horizontalLayout->addWidget(pauseResumeBtn);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);

        durationLabel_2 = new QLabel(frame);
        durationLabel_2->setObjectName("durationLabel_2");
        durationLabel_2->setAlignment(Qt::AlignmentFlag::AlignCenter);

        horizontalLayout->addWidget(durationLabel_2);

        rightSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(rightSpacer);


        verticalLayout_2->addWidget(frame);


        retranslateUi(Record);

        QMetaObject::connectSlotsByName(Record);
    } // setupUi

    void retranslateUi(QDialog *Record)
    {
        Record->setWindowTitle(QCoreApplication::translate("Record", "\345\275\225\351\237\263", nullptr));
        backButton->setText(QCoreApplication::translate("Record", "\350\277\224\345\233\236", nullptr));
        titleLabel->setText(QCoreApplication::translate("Record", "\345\275\225 \351\237\263", nullptr));
        backButton_2->setText(QString());
        timeLabel->setText(QCoreApplication::translate("Record", "00:00 / 01:00", nullptr));
        durationLabel->setText(QCoreApplication::translate("Record", "00:00:00", nullptr));
        startStopBtn->setText(QString());
        pauseResumeBtn->setText(QString());
        durationLabel_2->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Record: public Ui_Record {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_RECORD_H
