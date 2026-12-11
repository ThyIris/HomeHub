/********************************************************************************
** Form generated from reading UI file 'addschedule.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_ADDSCHEDULE_H
#define UI_ADDSCHEDULE_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_AddSchedule
{
public:
    QVBoxLayout *verticalLayout;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer_2;
    QLabel *titleLabel;
    QSpacerItem *horizontalSpacer_3;
    QHBoxLayout *timeLayout;
    QSpacerItem *horizontalSpacer_4;
    QVBoxLayout *hourLayout;
    QLabel *hourLabel;
    QComboBox *hourCombo;
    QVBoxLayout *minuteLayout;
    QLabel *minuteLabel;
    QComboBox *minuteCombo;
    QVBoxLayout *secondLayout;
    QLabel *secondLabel;
    QComboBox *secondCombo;
    QSpacerItem *horizontalSpacer_5;
    QHBoxLayout *horizontalLayout_2;
    QSpacerItem *horizontalSpacer_6;
    QLineEdit *infoEdit;
    QSpacerItem *horizontalSpacer_7;
    QHBoxLayout *buttonLayout;
    QSpacerItem *btnLeftSpacer;
    QPushButton *cancelBtn;
    QPushButton *okBtn;
    QSpacerItem *verticalSpacer;

    void setupUi(QDialog *AddSchedule)
    {
        if (AddSchedule->objectName().isEmpty())
            AddSchedule->setObjectName("AddSchedule");
        AddSchedule->resize(1024, 310);
        AddSchedule->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223 ================= */\n"
"QDialog#AddSchedule {\n"
"    background-color: #FFFFFF;\n"
"    border: 2px solid #E4E7EC;\n"
"    border-radius: 16px;\n"
"}\n"
"\n"
"/* ================= \346\240\207\351\242\230 ================= */\n"
"QLabel#titleLabel {\n"
"    color: #1E2A38;\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \346\227\266\345\210\206\347\247\222\346\240\207\347\255\276 ================= */\n"
"QLabel[timeLabel=\"true\"] {\n"
"    color: #667085;\n"
"    font-size: 16px;\n"
"    background: transparent;\n"
"    padding-bottom: 4px;\n"
"}\n"
"\n"
"/* ================= \346\227\266\351\227\264\344\270\213\346\213\211\346\241\206 ================= */\n"
"QComboBox {\n"
"    background-color: #F5F7FA;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 8px 12px;\n"
"    font-size: 16px;\n"
"    color: #1E2A38;\n"
"    min-height: 24px;\n"
"}\n"
"QComboBox:ho"
                        "ver { border: 1px solid #3B82F6; }\n"
"QComboBox::drop-down {\n"
"    border: none;\n"
"    width: 24px;\n"
"}\n"
"QComboBox::down-arrow {\n"
"    border-image: url(:/pics/Icons/pics/Icons/down.png);\n"
"}\n"
"QComboBox QAbstractItemView {\n"
"    background-color: #FFFFFF;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    selection-background-color: #EBF2FE;\n"
"    selection-color: #1E2A38;\n"
"    outline: none;\n"
"    padding: 4px;\n"
"    font-size: 15px;\n"
"}\n"
"\n"
"/* ================= \344\277\241\346\201\257\350\276\223\345\205\245 ================= */\n"
"QLineEdit#infoEdit {\n"
"    background-color: #F5F7FA;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 10px 14px;\n"
"    font-size: 15px;\n"
"    color: #1E2A38;\n"
"    min-height: 24px;\n"
"}\n"
"QLineEdit#infoEdit:focus {\n"
"    border: 1px solid #3B82F6;\n"
"    background-color: #FFFFFF;\n"
"}\n"
"\n"
"/* ================= \345\217\226\346\266\210\346\214\211\351\222\256 =============="
                        "=== */\n"
"QPushButton#cancelBtn {\n"
"    background-color: #F0F2F5;\n"
"    color: #1E2A38;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    font-size: 15px;\n"
"    min-height: 42px;\n"
"    min-width: 100px;\n"
"}\n"
"QPushButton#cancelBtn:hover   { background-color: #E4E7EC; }\n"
"QPushButton#cancelBtn:pressed { background-color: #D0D5DD; }\n"
"\n"
"/* ================= \347\241\256\345\256\232\346\214\211\351\222\256 ================= */\n"
"QPushButton#okBtn {\n"
"    background-color: rgb(48, 48, 48);\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    font-size: 15px;\n"
"    font-weight: bold;\n"
"    min-height: 42px;\n"
"    min-width: 100px;\n"
"}\n"
"QPushButton#okBtn:hover   { background-color: rgb(64, 64, 64); }\n"
"QPushButton#okBtn:pressed { background-color: rgb(80, 80, 80); }\n"
""));
        AddSchedule->setModal(true);
        verticalLayout = new QVBoxLayout(AddSchedule);
        verticalLayout->setSpacing(20);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(16, 8, 16, 0);
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);

        titleLabel = new QLabel(AddSchedule);
        titleLabel->setObjectName("titleLabel");
        titleLabel->setMinimumSize(QSize(0, 48));
        titleLabel->setMaximumSize(QSize(16777215, 48));

        horizontalLayout->addWidget(titleLabel);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_3);


        verticalLayout->addLayout(horizontalLayout);

        timeLayout = new QHBoxLayout();
        timeLayout->setSpacing(64);
        timeLayout->setObjectName("timeLayout");
        horizontalSpacer_4 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        timeLayout->addItem(horizontalSpacer_4);

        hourLayout = new QVBoxLayout();
        hourLayout->setSpacing(4);
        hourLayout->setObjectName("hourLayout");
        hourLabel = new QLabel(AddSchedule);
        hourLabel->setObjectName("hourLabel");
        hourLabel->setMaximumSize(QSize(16777215, 36));
        hourLabel->setAlignment(Qt::AlignmentFlag::AlignHCenter);
        hourLabel->setProperty("timeLabel", QVariant(true));

        hourLayout->addWidget(hourLabel);

        hourCombo = new QComboBox(AddSchedule);
        hourCombo->setObjectName("hourCombo");
        hourCombo->setMinimumSize(QSize(180, 42));
        hourCombo->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        hourCombo->setMaxVisibleItems(8);

        hourLayout->addWidget(hourCombo);


        timeLayout->addLayout(hourLayout);

        minuteLayout = new QVBoxLayout();
        minuteLayout->setSpacing(4);
        minuteLayout->setObjectName("minuteLayout");
        minuteLabel = new QLabel(AddSchedule);
        minuteLabel->setObjectName("minuteLabel");
        minuteLabel->setMaximumSize(QSize(16777215, 36));
        minuteLabel->setAlignment(Qt::AlignmentFlag::AlignHCenter);
        minuteLabel->setProperty("timeLabel", QVariant(true));

        minuteLayout->addWidget(minuteLabel);

        minuteCombo = new QComboBox(AddSchedule);
        minuteCombo->setObjectName("minuteCombo");
        minuteCombo->setMinimumSize(QSize(180, 42));
        minuteCombo->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        minuteCombo->setMaxVisibleItems(8);

        minuteLayout->addWidget(minuteCombo);


        timeLayout->addLayout(minuteLayout);

        secondLayout = new QVBoxLayout();
        secondLayout->setSpacing(4);
        secondLayout->setObjectName("secondLayout");
        secondLabel = new QLabel(AddSchedule);
        secondLabel->setObjectName("secondLabel");
        secondLabel->setMaximumSize(QSize(16777215, 36));
        secondLabel->setAlignment(Qt::AlignmentFlag::AlignHCenter);
        secondLabel->setProperty("timeLabel", QVariant(true));

        secondLayout->addWidget(secondLabel);

        secondCombo = new QComboBox(AddSchedule);
        secondCombo->setObjectName("secondCombo");
        secondCombo->setMinimumSize(QSize(180, 42));
        secondCombo->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        secondCombo->setMaxVisibleItems(8);

        secondLayout->addWidget(secondCombo);


        timeLayout->addLayout(secondLayout);

        horizontalSpacer_5 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        timeLayout->addItem(horizontalSpacer_5);


        verticalLayout->addLayout(timeLayout);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        horizontalSpacer_6 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer_6);

        infoEdit = new QLineEdit(AddSchedule);
        infoEdit->setObjectName("infoEdit");
        infoEdit->setMinimumSize(QSize(900, 46));

        horizontalLayout_2->addWidget(infoEdit);

        horizontalSpacer_7 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer_7);


        verticalLayout->addLayout(horizontalLayout_2);

        buttonLayout = new QHBoxLayout();
        buttonLayout->setSpacing(24);
        buttonLayout->setObjectName("buttonLayout");
        buttonLayout->setContentsMargins(-1, -1, 36, -1);
        btnLeftSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        buttonLayout->addItem(btnLeftSpacer);

        cancelBtn = new QPushButton(AddSchedule);
        cancelBtn->setObjectName("cancelBtn");
        cancelBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        buttonLayout->addWidget(cancelBtn);

        okBtn = new QPushButton(AddSchedule);
        okBtn->setObjectName("okBtn");
        okBtn->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        buttonLayout->addWidget(okBtn);


        verticalLayout->addLayout(buttonLayout);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(verticalSpacer);


        retranslateUi(AddSchedule);

        QMetaObject::connectSlotsByName(AddSchedule);
    } // setupUi

    void retranslateUi(QDialog *AddSchedule)
    {
        AddSchedule->setWindowTitle(QCoreApplication::translate("AddSchedule", "\346\267\273\345\212\240\346\227\245\347\250\213", nullptr));
        titleLabel->setText(QCoreApplication::translate("AddSchedule", "\346\267\273\345\212\240\346\227\245\347\250\213", nullptr));
        hourLabel->setText(QCoreApplication::translate("AddSchedule", "\346\227\266", nullptr));
        minuteLabel->setText(QCoreApplication::translate("AddSchedule", "\345\210\206", nullptr));
        secondLabel->setText(QCoreApplication::translate("AddSchedule", "\347\247\222", nullptr));
        infoEdit->setPlaceholderText(QCoreApplication::translate("AddSchedule", "\350\257\267\350\276\223\345\205\245\346\227\245\347\250\213\345\206\205\345\256\271\342\200\246", nullptr));
        cancelBtn->setText(QCoreApplication::translate("AddSchedule", "\345\217\226\346\266\210", nullptr));
        okBtn->setText(QCoreApplication::translate("AddSchedule", "\347\241\256\345\256\232", nullptr));
    } // retranslateUi

};

namespace Ui {
    class AddSchedule: public Ui_AddSchedule {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_ADDSCHEDULE_H
