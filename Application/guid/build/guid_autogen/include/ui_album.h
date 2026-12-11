/********************************************************************************
** Form generated from reading UI file 'album.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_ALBUM_H
#define UI_ALBUM_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Album
{
public:
    QWidget *fullscreenOverlay;
    QLabel *fullImage;
    QLabel *fullImageNext;
    QPushButton *fullBackBtn;
    QPushButton *fullDelBtn;
    QGridLayout *gridLayout;
    QWidget *mainWidget;
    QVBoxLayout *mainLayout;
    QHBoxLayout *topBarLayout;
    QPushButton *backButton;
    QSpacerItem *horizontalSpacer;
    QLabel *AlbumTitle;
    QSpacerItem *topSpacer;
    QPushButton *backButton_2;
    QListWidget *thumbList;

    void setupUi(QDialog *Album)
    {
        if (Album->objectName().isEmpty())
            Album->setObjectName("Album");
        Album->resize(1024, 600);
        Album->setMinimumSize(QSize(1024, 600));
        Album->setMaximumSize(QSize(1024, 600));
        Album->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#Album {\n"
"    background-color: rgb(240, 240, 240);\n"
"}\n"
"\n"
"QLabel#AlbumTitle {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 8px;\n"
"    text-align: left;\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* ================= \350\277\224\345\233\236\346\214\211\351\222\256 ================= */\n"
"QPushButton#backButton {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 8px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton_2 {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 8px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed { color: rgb(100, 100, 100);}\n"
""
                        "\n"
"/* ================= \347\274\251\347\225\245\345\233\276\347\275\221\346\240\274 ================= */\n"
"QListWidget#thumbList {\n"
"    background-color: rgb(240, 240, 240);\n"
"    border: none;\n"
"    outline: none;\n"
"}\n"
"QListWidget#thumbList::item {\n"
"    background: transparent;\n"
"    border: none;\n"
"}\n"
"QListWidget#thumbList::item:selected {\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \345\205\250\345\261\217\345\261\202 ================= */\n"
"QWidget#fullscreenOverlay {\n"
"    background-color: #000000;\n"
"}\n"
"QLabel#fullImage,\n"
"QLabel#fullImageNext {\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \345\205\250\345\261\217\350\277\224\345\233\236 / \345\210\240\351\231\244\346\214\211\351\222\256 ================= */\n"
"QPushButton#fullBackBtn,\n"
"QPushButton#fullDelBtn {\n"
"    color: #FFFFFF;\n"
"    background:transparent;\n"
"    border: none;\n"
"    border-radius: 20px;\n"
"    font-size: 16px;\n"
"    font-weight: bold"
                        ";\n"
"}\n"
"QPushButton#fullBackBtn:hover,\n"
"QPushButton#fullDelBtn:hover   { color: rgb(150, 150, 150); }\n"
"QPushButton#fullBackBtn:pressed,\n"
"QPushButton#fullDelBtn:pressed { color: rgb(150, 150, 150); }\n"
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
        fullscreenOverlay = new QWidget(Album);
        fullscreenOverlay->setObjectName("fullscreenOverlay");
        fullscreenOverlay->setGeometry(QRect(0, 0, 100, 30));
        fullscreenOverlay->setVisible(false);
        fullImage = new QLabel(fullscreenOverlay);
        fullImage->setObjectName("fullImage");
        fullImage->setGeometry(QRect(0, 0, 100, 100));
        fullImage->setScaledContents(true);
        fullImage->setAlignment(Qt::AlignmentFlag::AlignCenter);
        fullImageNext = new QLabel(fullscreenOverlay);
        fullImageNext->setObjectName("fullImageNext");
        fullImageNext->setGeometry(QRect(0, 0, 100, 100));
        fullImageNext->setVisible(false);
        fullImageNext->setScaledContents(true);
        fullImageNext->setAlignment(Qt::AlignmentFlag::AlignCenter);
        fullBackBtn = new QPushButton(fullscreenOverlay);
        fullBackBtn->setObjectName("fullBackBtn");
        fullBackBtn->setGeometry(QRect(16, 16, 80, 40));
        fullBackBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        fullDelBtn = new QPushButton(fullscreenOverlay);
        fullDelBtn->setObjectName("fullDelBtn");
        fullDelBtn->setGeometry(QRect(928, 16, 80, 40));
        fullDelBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        gridLayout = new QGridLayout(Album);
        gridLayout->setSpacing(0);
        gridLayout->setObjectName("gridLayout");
        gridLayout->setContentsMargins(0, 0, 0, 0);
        mainWidget = new QWidget(Album);
        mainWidget->setObjectName("mainWidget");
        mainLayout = new QVBoxLayout(mainWidget);
        mainLayout->setSpacing(16);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(16, 12, 16, 12);
        topBarLayout = new QHBoxLayout();
        topBarLayout->setSpacing(12);
        topBarLayout->setObjectName("topBarLayout");
        backButton = new QPushButton(mainWidget);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 40));
        backButton->setMaximumSize(QSize(80, 40));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon_black.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        topBarLayout->addWidget(backButton);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(horizontalSpacer);

        AlbumTitle = new QLabel(mainWidget);
        AlbumTitle->setObjectName("AlbumTitle");

        topBarLayout->addWidget(AlbumTitle);

        topSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        topBarLayout->addItem(topSpacer);

        backButton_2 = new QPushButton(mainWidget);
        backButton_2->setObjectName("backButton_2");
        backButton_2->setMinimumSize(QSize(80, 40));
        backButton_2->setMaximumSize(QSize(80, 40));
        backButton_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        topBarLayout->addWidget(backButton_2);


        mainLayout->addLayout(topBarLayout);

        thumbList = new QListWidget(mainWidget);
        thumbList->setObjectName("thumbList");
        thumbList->setFrameShape(QFrame::Shape::NoFrame);
        thumbList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAsNeeded);
        thumbList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        thumbList->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection);
        thumbList->setIconSize(QSize(164, 164));
        thumbList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);
        thumbList->setHorizontalScrollMode(QAbstractItemView::ScrollMode::ScrollPerItem);
        thumbList->setMovement(QListView::Movement::Static);
        thumbList->setFlow(QListView::Flow::LeftToRight);
        thumbList->setResizeMode(QListView::ResizeMode::Adjust);
        thumbList->setSpacing(0);
        thumbList->setGridSize(QSize(164, 164));
        thumbList->setViewMode(QListView::ViewMode::IconMode);
        thumbList->setUniformItemSizes(true);
        thumbList->setWordWrap(false);

        mainLayout->addWidget(thumbList);


        gridLayout->addWidget(mainWidget, 0, 0, 1, 1);


        retranslateUi(Album);

        QMetaObject::connectSlotsByName(Album);
    } // setupUi

    void retranslateUi(QDialog *Album)
    {
        Album->setWindowTitle(QCoreApplication::translate("Album", "\347\233\270\345\206\214", nullptr));
        fullBackBtn->setText(QCoreApplication::translate("Album", "\350\277\224\345\233\236", nullptr));
        fullDelBtn->setText(QCoreApplication::translate("Album", "\345\210\240\351\231\244", nullptr));
        backButton->setText(QCoreApplication::translate("Album", "\350\277\224\345\233\236", nullptr));
        AlbumTitle->setText(QCoreApplication::translate("Album", "\347\233\270 \345\206\214", nullptr));
        backButton_2->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Album: public Ui_Album {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_ALBUM_H
