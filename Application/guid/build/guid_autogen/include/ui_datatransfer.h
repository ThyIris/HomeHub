/********************************************************************************
** Form generated from reading UI file 'datatransfer.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DATATRANSFER_H
#define UI_DATATRANSFER_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DataTransfer
{
public:
    QHBoxLayout *mainLayout;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *backButton;
    QPushButton *exportTabBtn;
    QPushButton *importTabBtn;
    QSpacerItem *sideBottomSpacer;
    QWidget *rightArea;
    QVBoxLayout *rightLayout;
    QHBoxLayout *headerRow;
    QLabel *pageTitleLabel;
    QSpacerItem *headerSpacer;
    QLabel *pathHintLabel;
    QFrame *categoryBar;
    QHBoxLayout *categoryLayout;
    QPushButton *catAlbumBtn;
    QPushButton *catMusicBtn;
    QPushButton *catRecordBtn;
    QPushButton *catVideoBtn;
    QPushButton *catNoteBtn;
    QPushButton *catDbBtn;
    QListWidget *fileList;
    QHBoxLayout *bottomBarLayout;
    QLabel *countLabel;
    QSpacerItem *horizontalSpacer;
    QPushButton *deleteBtn;
    QSpacerItem *bottomSpacer;
    QPushButton *selectAllBtn;
    QPushButton *actionBtn;

    void setupUi(QDialog *DataTransfer)
    {
        if (DataTransfer->objectName().isEmpty())
            DataTransfer->setObjectName("DataTransfer");
        DataTransfer->resize(1024, 600);
        DataTransfer->setMinimumSize(QSize(1024, 600));
        DataTransfer->setMaximumSize(QSize(1024, 600));
        DataTransfer->setStyleSheet(QString::fromUtf8("/* ================= \344\270\273\347\252\227\345\217\243\350\203\214\346\231\257 ================= */\n"
"QDialog#DataTransfer {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"/* ================= \345\267\246\344\276\247\346\240\217\357\274\210\345\257\271\351\275\220 settings.ui\357\274\211 ================= */\n"
"QFrame#sideBar {\n"
"    background-color: #1E2A38;\n"
"}\n"
"\n"
"QPushButton#backButton {\n"
"    color: #FFFFFF;\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    text-align: left;\n"
"    padding-left: 20px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover {\n"
"    background-color: rgba(255, 255, 255, 25);\n"
"}\n"
"QPushButton#backButton:pressed {\n"
"    background-color: rgba(255, 255, 255, 45);\n"
"}\n"
"\n"
"QLabel#sideTitleLabel {\n"
"    color: #8A99A8;\n"
"    background: transparent;\n"
"    padding-left: 20px;\n"
"    font-size: 13px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"QPushButton#exportTabBtn,\n"
"QPushButton#"
                        "importTabBtn {\n"
"    color: #FFFFFF;\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    padding-left: 0px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#exportTabBtn:hover,\n"
"QPushButton#importTabBtn:hover {\n"
"    background-color: rgba(255, 255, 255, 15);\n"
"    color: #FFFFFF;\n"
"}\n"
"QPushButton#exportTabBtn:checked,\n"
"QPushButton#importTabBtn:checked {\n"
"    background-color: rgba(59, 130, 246, 50);\n"
"    color: #FFFFFF;\n"
"    border-left: 3px solid #3B82F6;\n"
"}\n"
"\n"
"/* ================= \345\217\263\344\276\247\344\270\273\345\214\272 ================= */\n"
"QWidget#rightArea {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"QLabel#pageTitleLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #000000;\n"
"    background: transparent;\n"
"}\n"
"\n"
"QLabel#pathHintLabel {\n"
"    color: #667085;\n"
"    font-size: 12px;\n"
"    margin-right:4px;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= "
                        "\351\241\266\351\203\250 6 \345\210\206\347\261\273\345\215\241\347\211\207\346\235\241 ================= */\n"
"QFrame#categoryBar {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"}\n"
"QFrame#categoryBar QPushButton {\n"
"    color: #1E2A38;\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    border-radius: 8px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"    padding: 6px 14px;\n"
"}\n"
"QFrame#categoryBar QPushButton:hover {\n"
"    background-color: #F5F7FA;\n"
"}\n"
"QFrame#categoryBar QPushButton:checked {\n"
"    background-color: #EBF2FE;\n"
"    color: #3B82F6;\n"
"}\n"
"\n"
"/* ================= \346\226\207\344\273\266\345\210\227\350\241\250\345\215\241\347\211\207 ================= */\n"
"QListWidget#fileList {\n"
"    background-color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 12px;\n"
"    outline: none;\n"
"    padding: 8px;\n"
"    font-size: 15px;\n"
"    color: #1E2A38;\n"
"}\n"
"QListWidget#fileList::item {\n"
"    height: 48px;\n"
""
                        "    padding-left: 16px;\n"
"    border-radius: 10px;\n"
"    border-bottom: 1px solid #F0F2F5;\n"
"}\n"
"QListWidget#fileList::item:hover {\n"
"    border-radius: 10px;\n"
"    background-color: #F5F7FA;\n"
"}\n"
"QListWidget#fileList::item:selected {\n"
"    border-radius: 10px;\n"
"    background-color: #EBF2FE;\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \345\272\225\351\203\250\346\240\217 ================= */\n"
"QLabel#countLabel {\n"
"    font-size: 16px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}\n"
"\n"
"QPushButton#selectAllBtn {\n"
"    background-color: #FFFFFF;\n"
"    color: #1E2A38;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    padding: 8px 20px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#selectAllBtn:hover {\n"
"    background-color: #E4E7EC;\n"
"}\n"
"\n"
"QPushButton#actionBtn {\n"
"    background-color: rgb(48, 48, 48);\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    padding: 8p"
                        "x 24px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#actionBtn:hover {\n"
"    background-color: rgb(64, 64, 64);\n"
"}\n"
"QPushButton#actionBtn:disabled {\n"
"    background-color: rgba(48, 48, 48, 100);\n"
"    color: #FFFFFF;\n"
"}\n"
"\n"
"/* ================= \346\273\232\345\212\250\346\235\241 ================= */\n"
"QScrollBar:vertical {\n"
"    background: transparent;\n"
"    width: 6px;\n"
"    margin: 4px 0;\n"
"}\n"
"QScrollBar::handle:vertical {\n"
"    background: #D0D5DD;\n"
"    border-radius: 3px;\n"
"    min-height: 30px;\n"
"}\n"
"QScrollBar::handle:vertical:hover {\n"
"    background: #B8C4D0;\n"
"}\n"
"QScrollBar::add-line:vertical,\n"
"QScrollBar::sub-line:vertical {\n"
"    height: 0;\n"
"}\n"
"QScrollBar::add-page:vertical,\n"
"QScrollBar::sub-page:vertical {\n"
"    background: transparent;\n"
"}\n"
"\n"
"QPushButton#deleteBtn {\n"
"    background-color: #DC2626;\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    padding: "
                        "8px 20px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#deleteBtn:hover {\n"
"    background-color: #B91C1C;\n"
"}\n"
"QPushButton#deleteBtn:pressed {\n"
"    background-color: #991B1B;\n"
"}\n"
"QPushButton#deleteBtn:disabled {\n"
"    background-color: rgba(220, 38, 38, 90);\n"
"    color: #FFFFFF;\n"
"}\n"
""));
        mainLayout = new QHBoxLayout(DataTransfer);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 0);
        sideBar = new QFrame(DataTransfer);
        sideBar->setObjectName("sideBar");
        sideBar->setMinimumSize(QSize(220, 0));
        sideBar->setMaximumSize(QSize(220, 16777215));
        sideBarLayout = new QVBoxLayout(sideBar);
        sideBarLayout->setSpacing(8);
        sideBarLayout->setObjectName("sideBarLayout");
        sideBarLayout->setContentsMargins(0, 12, 0, 12);
        backButton = new QPushButton(sideBar);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(0, 48));
        backButton->setMaximumSize(QSize(16777215, 48));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        sideBarLayout->addWidget(backButton);

        exportTabBtn = new QPushButton(sideBar);
        exportTabBtn->setObjectName("exportTabBtn");
        exportTabBtn->setMinimumSize(QSize(0, 52));
        exportTabBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        exportTabBtn->setCheckable(true);

        sideBarLayout->addWidget(exportTabBtn);

        importTabBtn = new QPushButton(sideBar);
        importTabBtn->setObjectName("importTabBtn");
        importTabBtn->setMinimumSize(QSize(0, 52));
        importTabBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        importTabBtn->setCheckable(true);

        sideBarLayout->addWidget(importTabBtn);

        sideBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        sideBarLayout->addItem(sideBottomSpacer);


        mainLayout->addWidget(sideBar);

        rightArea = new QWidget(DataTransfer);
        rightArea->setObjectName("rightArea");
        rightLayout = new QVBoxLayout(rightArea);
        rightLayout->setSpacing(16);
        rightLayout->setObjectName("rightLayout");
        rightLayout->setContentsMargins(32, 24, 32, 24);
        headerRow = new QHBoxLayout();
        headerRow->setObjectName("headerRow");
        pageTitleLabel = new QLabel(rightArea);
        pageTitleLabel->setObjectName("pageTitleLabel");

        headerRow->addWidget(pageTitleLabel);

        headerSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        headerRow->addItem(headerSpacer);

        pathHintLabel = new QLabel(rightArea);
        pathHintLabel->setObjectName("pathHintLabel");

        headerRow->addWidget(pathHintLabel);


        rightLayout->addLayout(headerRow);

        categoryBar = new QFrame(rightArea);
        categoryBar->setObjectName("categoryBar");
        categoryBar->setMinimumSize(QSize(0, 56));
        categoryBar->setMaximumSize(QSize(16777215, 56));
        categoryLayout = new QHBoxLayout(categoryBar);
        categoryLayout->setSpacing(8);
        categoryLayout->setObjectName("categoryLayout");
        categoryLayout->setContentsMargins(12, 8, 12, 8);
        catAlbumBtn = new QPushButton(categoryBar);
        catAlbumBtn->setObjectName("catAlbumBtn");
        catAlbumBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catAlbumBtn->setCheckable(true);

        categoryLayout->addWidget(catAlbumBtn);

        catMusicBtn = new QPushButton(categoryBar);
        catMusicBtn->setObjectName("catMusicBtn");
        catMusicBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catMusicBtn->setCheckable(true);

        categoryLayout->addWidget(catMusicBtn);

        catRecordBtn = new QPushButton(categoryBar);
        catRecordBtn->setObjectName("catRecordBtn");
        catRecordBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catRecordBtn->setCheckable(true);

        categoryLayout->addWidget(catRecordBtn);

        catVideoBtn = new QPushButton(categoryBar);
        catVideoBtn->setObjectName("catVideoBtn");
        catVideoBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catVideoBtn->setCheckable(true);

        categoryLayout->addWidget(catVideoBtn);

        catNoteBtn = new QPushButton(categoryBar);
        catNoteBtn->setObjectName("catNoteBtn");
        catNoteBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catNoteBtn->setCheckable(true);

        categoryLayout->addWidget(catNoteBtn);

        catDbBtn = new QPushButton(categoryBar);
        catDbBtn->setObjectName("catDbBtn");
        catDbBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        catDbBtn->setCheckable(true);

        categoryLayout->addWidget(catDbBtn);


        rightLayout->addWidget(categoryBar);

        fileList = new QListWidget(rightArea);
        fileList->setObjectName("fileList");
        fileList->setLayoutDirection(Qt::LayoutDirection::LeftToRight);
        fileList->setFrameShape(QFrame::Shape::NoFrame);
        fileList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        fileList->setSelectionMode(QAbstractItemView::SelectionMode::MultiSelection);
        fileList->setIconSize(QSize(32, 32));
        fileList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        fileList->setUniformItemSizes(true);

        rightLayout->addWidget(fileList);

        bottomBarLayout = new QHBoxLayout();
        bottomBarLayout->setSpacing(12);
        bottomBarLayout->setObjectName("bottomBarLayout");
        countLabel = new QLabel(rightArea);
        countLabel->setObjectName("countLabel");

        bottomBarLayout->addWidget(countLabel);

        horizontalSpacer = new QSpacerItem(16, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        bottomBarLayout->addItem(horizontalSpacer);

        deleteBtn = new QPushButton(rightArea);
        deleteBtn->setObjectName("deleteBtn");
        deleteBtn->setMinimumSize(QSize(104, 42));
        deleteBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        bottomBarLayout->addWidget(deleteBtn);

        bottomSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        bottomBarLayout->addItem(bottomSpacer);

        selectAllBtn = new QPushButton(rightArea);
        selectAllBtn->setObjectName("selectAllBtn");
        selectAllBtn->setMinimumSize(QSize(104, 42));
        selectAllBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        bottomBarLayout->addWidget(selectAllBtn);

        actionBtn = new QPushButton(rightArea);
        actionBtn->setObjectName("actionBtn");
        actionBtn->setMinimumSize(QSize(120, 42));
        actionBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        bottomBarLayout->addWidget(actionBtn);


        rightLayout->addLayout(bottomBarLayout);


        mainLayout->addWidget(rightArea);


        retranslateUi(DataTransfer);

        QMetaObject::connectSlotsByName(DataTransfer);
    } // setupUi

    void retranslateUi(QDialog *DataTransfer)
    {
        DataTransfer->setWindowTitle(QCoreApplication::translate("DataTransfer", "\346\225\260\346\215\256\345\257\274\345\205\245\345\257\274\345\207\272", nullptr));
        backButton->setText(QCoreApplication::translate("DataTransfer", "\350\277\224\345\233\236", nullptr));
        exportTabBtn->setText(QCoreApplication::translate("DataTransfer", "\345\257\274 \345\207\272", nullptr));
        importTabBtn->setText(QCoreApplication::translate("DataTransfer", "\345\257\274 \345\205\245", nullptr));
        pageTitleLabel->setText(QCoreApplication::translate("DataTransfer", "\346\225\260\346\215\256\345\257\274\345\207\272", nullptr));
        pathHintLabel->setText(QCoreApplication::translate("DataTransfer", "\346\272\220\347\233\256\345\275\225\357\274\232", nullptr));
        catAlbumBtn->setText(QCoreApplication::translate("DataTransfer", "\347\233\270\345\206\214", nullptr));
        catMusicBtn->setText(QCoreApplication::translate("DataTransfer", "\351\237\263\344\271\220", nullptr));
        catRecordBtn->setText(QCoreApplication::translate("DataTransfer", "\345\275\225\351\237\263", nullptr));
        catVideoBtn->setText(QCoreApplication::translate("DataTransfer", "\350\247\206\351\242\221", nullptr));
        catNoteBtn->setText(QCoreApplication::translate("DataTransfer", "\347\254\224\350\256\260", nullptr));
        catDbBtn->setText(QCoreApplication::translate("DataTransfer", "\346\225\260\346\215\256\345\272\223", nullptr));
        countLabel->setText(QCoreApplication::translate("DataTransfer", "\345\267\262\351\200\211 0 / 0 \351\241\271", nullptr));
        deleteBtn->setText(QCoreApplication::translate("DataTransfer", "\345\210\240\351\231\244", nullptr));
        selectAllBtn->setText(QCoreApplication::translate("DataTransfer", "\345\205\250\351\200\211", nullptr));
        actionBtn->setText(QCoreApplication::translate("DataTransfer", "\345\257\274\345\207\272", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DataTransfer: public Ui_DataTransfer {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DATATRANSFER_H
