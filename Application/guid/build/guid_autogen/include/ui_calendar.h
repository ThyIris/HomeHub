/********************************************************************************
** Form generated from reading UI file 'calendar.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CALENDAR_H
#define UI_CALENDAR_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCalendarWidget>
#include <QtWidgets/QDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_Calendar
{
public:
    QVBoxLayout *verticalLayout;
    QHBoxLayout *topBarLayout;
    QPushButton *backButton;
    QSpacerItem *topSpacer;
    QLabel *TitleLabel;
    QSpacerItem *horizontalSpacer;
    QPushButton *backButton_2;
    QHBoxLayout *horizontalLayout;
    QCalendarWidget *calendarWidget;
    QVBoxLayout *rightLayout;
    QLabel *dateTitleLabel;
    QListWidget *scheduleList;
    QPushButton *addButton;

    void setupUi(QDialog *Calendar)
    {
        if (Calendar->objectName().isEmpty())
            Calendar->setObjectName("Calendar");
        Calendar->resize(1024, 600);
        Calendar->setMinimumSize(QSize(1024, 600));
        Calendar->setMaximumSize(QSize(1024, 600));
        Calendar->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#Calendar {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"QLabel#TitleLabel {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* ================= \350\277\224\345\233\236\346\214\211\351\222\256 ================= */\n"
"QPushButton#backButton, QPushButton#backButton_2 {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 8px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"QPushButton#backButton:hover { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed { color: rgb(100, 100, 100);}\n"
"\n"
"/* ================= \346\227\245\345\216\206 ================= */\n"
"QCalendarWidget#calendarWidget {\n"
"    background-color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 12px;\n"
"}\n"
"QCalendarWidget QWidget#qt_calendar_navigat"
                        "ionbar {\n"
"    background-color: #FFFFFF;\n"
"    border-top-left-radius: 12px;\n"
"    border-top-right-radius: 12px;\n"
"}\n"
"\n"
"QCalendarWidget QToolButton {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding: 8px 10px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QCalendarWidget QToolButton:hover { background-color: #EBF2FE; border-radius: 6px; }\n"
"QCalendarWidget QAbstractItemView:enabled {\n"
"    background-color: #FFFFFF;\n"
"    color: #1E2A38;\n"
"    selection-background-color: #3B82F6;\n"
"    selection-color: #FFFFFF;\n"
"    font-size: 16px;\n"
"    outline: none;\n"
"}\n"
"QCalendarWidget QAbstractItemView:disabled {\n"
"    color: #C7D3E6;\n"
"}\n"
"\n"
"/* ================= \345\217\263\344\276\247\346\227\245\346\234\237\346\240\207\351\242\230 ================= */\n"
"QLabel#dateTitleLabel {\n"
"    color: #1E2A38;\n"
"    font-size: 20px;\n"
"    font-weight: bold;\n"
"    background: transparent;\n"
"    margin-left:8px;\n"
""
                        "}\n"
"\n"
"/* ================= \346\227\245\347\250\213\345\210\227\350\241\250 ================= */\n"
"QListWidget#scheduleList {\n"
"    background-color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 12px;\n"
"    outline: none;\n"
"    font-size: 15px;\n"
"    color: #1E2A38;\n"
"}\n"
"QListWidget#scheduleList::item {\n"
"    height: 48px;\n"
"    padding-left: 20px;\n"
"    border-bottom: 1px solid #F0F2F5;\n"
"}\n"
"QListWidget#scheduleList::item:hover   { background-color: #F5F7FA; }\n"
"QListWidget#scheduleList::item:selected {\n"
"    background-color: #EBF2FE;\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \346\267\273\345\212\240\346\214\211\351\222\256 ================= */\n"
"QPushButton#addButton {\n"
"    background-color: rgb(48, 48, 48);\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"    min-height: 48px;\n"
"}\n"
"QPushButton#addButton:hover   { background-color: rgb(64, 64, 64); }\n"
"\n"
""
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
        verticalLayout = new QVBoxLayout(Calendar);
        verticalLayout->setSpacing(16);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(16, 12, 16, 12);
        topBarLayout = new QHBoxLayout();
        topBarLayout->setSpacing(12);
        topBarLayout->setObjectName("topBarLayout");
        backButton = new QPushButton(Calendar);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 40));
        backButton->setMaximumSize(QSize(80, 40));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon_black.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        topBarLayout->addWidget(backButton);

        topSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(topSpacer);

        TitleLabel = new QLabel(Calendar);
        TitleLabel->setObjectName("TitleLabel");

        topBarLayout->addWidget(TitleLabel);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(horizontalSpacer);

        backButton_2 = new QPushButton(Calendar);
        backButton_2->setObjectName("backButton_2");
        backButton_2->setMinimumSize(QSize(80, 40));
        backButton_2->setMaximumSize(QSize(80, 40));
        backButton_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        topBarLayout->addWidget(backButton_2);


        verticalLayout->addLayout(topBarLayout);

        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(32);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalLayout->setContentsMargins(12, -1, 12, 12);
        calendarWidget = new QCalendarWidget(Calendar);
        calendarWidget->setObjectName("calendarWidget");
        calendarWidget->setMinimumSize(QSize(480, 480));
        calendarWidget->setGridVisible(false);
        calendarWidget->setSelectionMode(QCalendarWidget::SelectionMode::SingleSelection);
        calendarWidget->setHorizontalHeaderFormat(QCalendarWidget::HorizontalHeaderFormat::ShortDayNames);
        calendarWidget->setVerticalHeaderFormat(QCalendarWidget::VerticalHeaderFormat::NoVerticalHeader);
        calendarWidget->setNavigationBarVisible(true);
        calendarWidget->setDateEditEnabled(false);

        horizontalLayout->addWidget(calendarWidget);

        rightLayout = new QVBoxLayout();
        rightLayout->setSpacing(12);
        rightLayout->setObjectName("rightLayout");
        rightLayout->setContentsMargins(-1, 4, -1, -1);
        dateTitleLabel = new QLabel(Calendar);
        dateTitleLabel->setObjectName("dateTitleLabel");
        dateTitleLabel->setAlignment(Qt::AlignmentFlag::AlignLeft|Qt::AlignmentFlag::AlignVCenter);

        rightLayout->addWidget(dateTitleLabel);

        scheduleList = new QListWidget(Calendar);
        scheduleList->setObjectName("scheduleList");
        scheduleList->setMaximumSize(QSize(16777215, 480));
        scheduleList->setFrameShape(QFrame::Shape::NoFrame);
        scheduleList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        scheduleList->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection);
        scheduleList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);

        rightLayout->addWidget(scheduleList);

        addButton = new QPushButton(Calendar);
        addButton->setObjectName("addButton");
        addButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        rightLayout->addWidget(addButton);


        horizontalLayout->addLayout(rightLayout);

        horizontalLayout->setStretch(0, 5);
        horizontalLayout->setStretch(1, 3);

        verticalLayout->addLayout(horizontalLayout);


        retranslateUi(Calendar);

        QMetaObject::connectSlotsByName(Calendar);
    } // setupUi

    void retranslateUi(QDialog *Calendar)
    {
        Calendar->setWindowTitle(QCoreApplication::translate("Calendar", "\346\227\245\347\250\213\346\217\220\351\206\222", nullptr));
        backButton->setText(QCoreApplication::translate("Calendar", "\350\277\224\345\233\236", nullptr));
        TitleLabel->setText(QCoreApplication::translate("Calendar", "\346\227\245 \347\250\213", nullptr));
        backButton_2->setText(QString());
        dateTitleLabel->setText(QCoreApplication::translate("Calendar", "\345\275\223\346\227\245\346\217\220\351\206\222", nullptr));
        addButton->setText(QCoreApplication::translate("Calendar", "\357\274\213  \346\267\273\345\212\240\346\227\245\347\250\213", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Calendar: public Ui_Calendar {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CALENDAR_H
