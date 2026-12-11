/********************************************************************************
** Form generated from reading UI file 'note.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_NOTE_H
#define UI_NOTE_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Note
{
public:
    QHBoxLayout *mainLayout;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *backButton;
    QPushButton *newNoteButton;
    QListWidget *noteList;
    QWidget *editArea;
    QVBoxLayout *editAreaLayout;
    QLineEdit *titleEdit;
    QFrame *divider;
    QTextEdit *contentEdit;

    void setupUi(QDialog *Note)
    {
        if (Note->objectName().isEmpty())
            Note->setObjectName("Note");
        Note->resize(1024, 600);
        Note->setMinimumSize(QSize(1024, 600));
        Note->setMaximumSize(QSize(1024, 600));
        Note->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#Note {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"/* ================= \345\267\246\344\276\247\346\240\217 ================= */\n"
"QFrame#sideBar {\n"
"    background-color: #FFFFFF;\n"
"    border: none;\n"
"    border-right: 1px solid #E4E7EC;\n"
"}\n"
"\n"
"QPushButton#backButton {\n"
"    color: rgb(0, 0, 0);\n"
"    background: transparent;\n"
"    border: none;\n"
"    padding-left: 12px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed { color: rgb(100, 100, 100);}\n"
"\n"
"QLabel#sideTitleLabel {\n"
"    font-size: 20px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}\n"
"\n"
"QPushButton#newNoteButton {\n"
"    color: #FFFFFF;\n"
"    background-color: rgb(40, 40, 40);;\n"
"    border: none;\n"
"    border-radius: 16px;\n"
"    font-size: 14px;\n"
""
                        "    font-weight: bold;\n"
"    margin: 2px 16px;\n"
"}\n"
"QPushButton#newNoteButton:hover { background-color: rgb(80, 80, 80); }\n"
"QPushButton#newNoteButton:pressed { background-color: rgb(120, 120, 120); }\n"
"\n"
"QListWidget#noteList {\n"
"    background: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    font-size: 14px;\n"
"    color: #1E2A38;\n"
"}\n"
"QListWidget#noteList::item {\n"
"    height: 44px;\n"
"    padding-left: 12px;\n"
"    border-radius: 8px;\n"
"    margin: 2px 0;\n"
"}\n"
"QListWidget#noteList::item:hover { background-color: #F5F7FA; }\n"
"QListWidget#noteList::item:selected {\n"
"    background-color: #EBF2FE;\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \345\217\263\344\276\247\347\274\226\350\276\221\345\214\272 ================= */\n"
"QWidget#editArea {\n"
"    background-color: #FFFFFF;\n"
"}\n"
"\n"
"QLineEdit#titleEdit {\n"
"    border: none;\n"
"    background: transparent;\n"
"    font-size: 28px;\n"
"    font-weight: bold;\n"
"    color: #1E2A3"
                        "8;\n"
"    padding: 0;\n"
"}\n"
"QLineEdit#titleEdit:focus {\n"
"    border: none;\n"
"}\n"
"\n"
"QFrame#divider {\n"
"    background-color: #E4E7EC;\n"
"    border: none;\n"
"}\n"
"\n"
"QTextEdit#contentEdit {\n"
"    border: none;\n"
"    background: transparent;\n"
"    font-size: 16px;\n"
"    color: #1E2A38;\n"
"    padding: 4px 0;\n"
"}\n"
"\n"
"/* ================= \346\273\232\345\212\250\346\235\241\357\274\210\347\253\226\347\233\264\357\274\211 ================= */\n"
"QScrollBar:vertical {\n"
"    background: transparent;\n"
"    width: 12px;\n"
"    margin: 0;\n"
"}\n"
"QScrollBar::handle:vertical {\n"
"    background: #D0D5DD;\n"
"    border-radius: 6px;\n"
"    min-height: 30px;\n"
"}\n"
"QScrollBar::handle:vertical:hover { background: #B8C4D0; }\n"
"QScrollBar::add-line:vertical,\n"
"QScrollBar::sub-line:vertical { height: 0; }\n"
"QScrollBar::add-page:vertical,\n"
"QScrollBar::sub-page:vertical { background: transparent; }\n"
"\n"
"/* ================= \346\273\232\345\212\250\346\235\241\357\274"
                        "\210\346\260\264\345\271\263\357\274\211 ================= */\n"
"QScrollBar:horizontal {\n"
"    background: transparent;\n"
"    height: 8px;\n"
"    margin: 0;\n"
"}\n"
"QScrollBar::handle:horizontal {\n"
"    background: #D0D5DD;\n"
"    border-radius: 4px;\n"
"    min-width: 30px;\n"
"}\n"
"QScrollBar::handle:horizontal:hover { background: #B8C4D0; }\n"
"QScrollBar::add-line:horizontal,\n"
"QScrollBar::sub-line:horizontal { width: 0; }\n"
"QScrollBar::add-page:horizontal,\n"
"QScrollBar::sub-page:horizontal { background: transparent; }\n"
""));
        mainLayout = new QHBoxLayout(Note);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 0);
        sideBar = new QFrame(Note);
        sideBar->setObjectName("sideBar");
        sideBar->setMinimumSize(QSize(240, 0));
        sideBar->setMaximumSize(QSize(240, 16777215));
        sideBar->setFrameShape(QFrame::Shape::NoFrame);
        sideBarLayout = new QVBoxLayout(sideBar);
        sideBarLayout->setSpacing(12);
        sideBarLayout->setObjectName("sideBarLayout");
        sideBarLayout->setContentsMargins(16, 16, 16, 16);
        backButton = new QPushButton(sideBar);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 36));
        backButton->setMaximumSize(QSize(80, 36));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon_black.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        sideBarLayout->addWidget(backButton, 0, Qt::AlignmentFlag::AlignLeft);

        newNoteButton = new QPushButton(sideBar);
        newNoteButton->setObjectName("newNoteButton");
        newNoteButton->setMinimumSize(QSize(0, 40));
        newNoteButton->setMaximumSize(QSize(16777215, 40));
        newNoteButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        sideBarLayout->addWidget(newNoteButton);

        noteList = new QListWidget(sideBar);
        noteList->setObjectName("noteList");
        noteList->setFrameShape(QFrame::Shape::NoFrame);
        noteList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        noteList->setVerticalScrollMode(QAbstractItemView::ScrollMode::ScrollPerPixel);

        sideBarLayout->addWidget(noteList);


        mainLayout->addWidget(sideBar);

        editArea = new QWidget(Note);
        editArea->setObjectName("editArea");
        QFont font;
        font.setBold(false);
        editArea->setFont(font);
        editAreaLayout = new QVBoxLayout(editArea);
        editAreaLayout->setSpacing(12);
        editAreaLayout->setObjectName("editAreaLayout");
        editAreaLayout->setContentsMargins(28, 24, 28, 24);
        titleEdit = new QLineEdit(editArea);
        titleEdit->setObjectName("titleEdit");

        editAreaLayout->addWidget(titleEdit);

        divider = new QFrame(editArea);
        divider->setObjectName("divider");
        divider->setMinimumSize(QSize(0, 1));
        divider->setMaximumSize(QSize(16777215, 1));
        divider->setFrameShape(QFrame::Shape::NoFrame);

        editAreaLayout->addWidget(divider);

        contentEdit = new QTextEdit(editArea);
        contentEdit->setObjectName("contentEdit");
        contentEdit->setFont(font);
        contentEdit->setHtml(QString::fromUtf8("<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.0//EN\" \"http://www.w3.org/TR/REC-html40/strict.dtd\">\n"
"<html><head><meta name=\"qrichtext\" content=\"1\" /><meta charset=\"utf-8\" /><style type=\"text/css\">\n"
"p, li { white-space: pre-wrap; }\n"
"hr { height: 1px; border-width: 0; }\n"
"li.unchecked::marker { content: \"\\2610\"; }\n"
"li.checked::marker { content: \"\\2612\"; }\n"
"</style></head><body style=\" font-family:'Microsoft YaHei UI'; font-size:16px; font-weight:400; font-style:normal;\">\n"
"<p style=\"-qt-paragraph-type:empty; margin-top:0px; margin-bottom:0px; margin-left:0px; margin-right:0px; -qt-block-indent:0; text-indent:0px;\"><br /></p></body></html>"));

        editAreaLayout->addWidget(contentEdit);


        mainLayout->addWidget(editArea);


        retranslateUi(Note);

        QMetaObject::connectSlotsByName(Note);
    } // setupUi

    void retranslateUi(QDialog *Note)
    {
        Note->setWindowTitle(QCoreApplication::translate("Note", "\350\256\260\344\272\213\346\234\254", nullptr));
        backButton->setText(QCoreApplication::translate("Note", "\350\277\224\345\233\236", nullptr));
        newNoteButton->setText(QCoreApplication::translate("Note", "\357\274\213  \346\226\260\345\273\272\347\254\224\350\256\260", nullptr));
        titleEdit->setText(QString());
        titleEdit->setPlaceholderText(QCoreApplication::translate("Note", "\350\257\267\350\276\223\345\205\245\347\254\224\350\256\260\346\240\207\351\242\230", nullptr));
        contentEdit->setPlaceholderText(QCoreApplication::translate("Note", "\345\234\250\350\277\231\351\207\214\345\274\200\345\247\213\350\256\260\345\275\225...", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Note: public Ui_Note {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_NOTE_H
