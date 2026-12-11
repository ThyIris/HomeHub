/********************************************************************************
** Form generated from reading UI file 'wificonfigdialog.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIFICONFIGDIALOG_H
#define UI_WIFICONFIGDIALOG_H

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

class Ui_WifiConfigDialog
{
public:
    QVBoxLayout *verticalLayout;
    QLabel *titleLabel;
    QHBoxLayout *formLayout;
    QVBoxLayout *prioLayout;
    QLabel *prioLabel;
    QComboBox *priorityCombo;
    QVBoxLayout *pwdLayout;
    QLabel *pwdLabel;
    QLineEdit *passwordEdit;
    QLabel *statusLabel;
    QHBoxLayout *btnLayout;
    QSpacerItem *horizontalSpacer;
    QPushButton *cancelBtn;
    QPushButton *okBtn;
    QSpacerItem *verticalSpacer;

    void setupUi(QDialog *WifiConfigDialog)
    {
        if (WifiConfigDialog->objectName().isEmpty())
            WifiConfigDialog->setObjectName("WifiConfigDialog");
        WifiConfigDialog->resize(1024, 310);
        WifiConfigDialog->setStyleSheet(QString::fromUtf8("QDialog {\n"
"    background-color: #FFFFFF;\n"
"}\n"
"QLabel#titleLabel {\n"
"    color: #1E2A38;\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    background: transparent;\n"
"}\n"
"QLabel#prioLabel, QLabel#pwdLabel {\n"
"    color: #667085;\n"
"    font-size: 16px;\n"
"    background: transparent;\n"
"}\n"
"QLabel#statusLabel {\n"
"    color: #3B82F6;\n"
"    font-size: 15px;\n"
"    background: transparent;\n"
"}\n"
"QComboBox#priorityCombo {\n"
"    background-color: #F5F7FA;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 8px 14px;\n"
"    font-size: 16px;\n"
"    color: #1E2A38;\n"
"    min-height: 24px;\n"
"}\n"
"QComboBox#priorityCombo:hover {\n"
"    border: 1px solid #3B82F6;\n"
"    background-color: #FFFFFF;\n"
"}\n"
"QComboBox#priorityCombo:on {\n"
"    border: 1px solid #3B82F6;\n"
"    background-color: #FFFFFF;\n"
"}\n"
"QComboBox#priorityCombo::drop-down {\n"
"    subcontrol-origin: padding;\n"
"    subcontrol-position: top right;\n"
"    width: 28px;"
                        "\n"
"    border: none;\n"
"    background: transparent;\n"
"}\n"
"QComboBox#priorityCombo::down-arrow {\n"
"    image: url(:/pics/Icons/pics/Icons/down.png);\n"
"    width: 14px;\n"
"    height: 14px;\n"
"}\n"
"QComboBox#priorityCombo QAbstractItemView {\n"
"    background-color: #FFFFFF;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 4px;\n"
"    font-size: 16px;\n"
"    color: #1E2A38;\n"
"    outline: none;\n"
"}\n"
"QComboBox#priorityCombo QAbstractItemView::item {\n"
"    min-height: 36px;\n"
"    padding: 6px 12px;\n"
"    border-radius: 6px;\n"
"    color: #1E2A38;\n"
"}\n"
"QComboBox#priorityCombo QAbstractItemView::item:selected {\n"
"    background-color: #EBF2FE;\n"
"    color: #1E2A38;\n"
"}\n"
"QComboBox#priorityCombo QAbstractItemView::item:hover {\n"
"    background-color: #F5F7FA;\n"
"    color: #1E2A38;\n"
"}\n"
"QScrollBar:vertical {\n"
"    background: transparent;\n"
"    width: 8px;\n"
"    margin: 4px 2px 4px 2px;\n"
"    border-radius: 4px;\n"
"}\n"
"QScr"
                        "ollBar::handle:vertical {\n"
"    background: #CBD5E1;\n"
"    min-height: 28px;\n"
"    border-radius: 4px;\n"
"}\n"
"QScrollBar::handle:vertical:hover {\n"
"    background: #94A3B8;\n"
"}\n"
"QScrollBar::handle:vertical:pressed {\n"
"    background: #64748B;\n"
"}\n"
"QScrollBar::add-line:vertical,\n"
"QScrollBar::sub-line:vertical {\n"
"    height: 0px;\n"
"    width: 0px;\n"
"    border: none;\n"
"    background: none;\n"
"}\n"
"QScrollBar::add-page:vertical,\n"
"QScrollBar::sub-page:vertical {\n"
"    background: transparent;\n"
"}\n"
"QLineEdit#passwordEdit {\n"
"    background-color: #F5F7FA;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 10px 14px;\n"
"    font-size: 15px;\n"
"    color: #1E2A38;\n"
"    min-height: 24px;\n"
"}\n"
"QLineEdit#passwordEdit:focus {\n"
"    border: 1px solid #3B82F6;\n"
"    background-color: #FFFFFF;\n"
"}\n"
"QPushButton#cancelBtn {\n"
"    background-color: #F0F2F5;\n"
"    color: #1E2A38;\n"
"    border: none;\n"
"    border-radius: 10p"
                        "x;\n"
"    font-size: 16px;\n"
"    min-height: 42px;\n"
"    min-width: 100px;\n"
"}\n"
"QPushButton#cancelBtn:hover {\n"
"    background-color: #E4E7EC;\n"
"}\n"
"QPushButton#cancelBtn:pressed {\n"
"    background-color: #D0D5DD;\n"
"}\n"
"QPushButton#okBtn {\n"
"    background-color: rgb(48, 48, 48);\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"    min-height: 42px;\n"
"    min-width: 100px;\n"
"}\n"
"QPushButton#okBtn:hover {\n"
"    background-color: rgb(64, 64, 64);\n"
"}\n"
"QPushButton#okBtn:pressed {\n"
"    background-color: rgb(80, 80, 80);\n"
"}"));
        verticalLayout = new QVBoxLayout(WifiConfigDialog);
        verticalLayout->setSpacing(14);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(24, 16, 24, 16);
        titleLabel = new QLabel(WifiConfigDialog);
        titleLabel->setObjectName("titleLabel");

        verticalLayout->addWidget(titleLabel);

        formLayout = new QHBoxLayout();
        formLayout->setSpacing(24);
        formLayout->setObjectName("formLayout");
        prioLayout = new QVBoxLayout();
        prioLayout->setSpacing(6);
        prioLayout->setObjectName("prioLayout");
        prioLabel = new QLabel(WifiConfigDialog);
        prioLabel->setObjectName("prioLabel");

        prioLayout->addWidget(prioLabel);

        priorityCombo = new QComboBox(WifiConfigDialog);
        priorityCombo->setObjectName("priorityCombo");
        priorityCombo->setMinimumSize(QSize(200, 42));
        priorityCombo->setFocusPolicy(Qt::FocusPolicy::NoFocus);
        priorityCombo->setMaxVisibleItems(8);

        prioLayout->addWidget(priorityCombo);


        formLayout->addLayout(prioLayout);

        pwdLayout = new QVBoxLayout();
        pwdLayout->setSpacing(6);
        pwdLayout->setObjectName("pwdLayout");
        pwdLabel = new QLabel(WifiConfigDialog);
        pwdLabel->setObjectName("pwdLabel");

        pwdLayout->addWidget(pwdLabel);

        passwordEdit = new QLineEdit(WifiConfigDialog);
        passwordEdit->setObjectName("passwordEdit");
        passwordEdit->setMinimumSize(QSize(520, 46));

        pwdLayout->addWidget(passwordEdit);


        formLayout->addLayout(pwdLayout);


        verticalLayout->addLayout(formLayout);

        statusLabel = new QLabel(WifiConfigDialog);
        statusLabel->setObjectName("statusLabel");

        verticalLayout->addWidget(statusLabel);

        btnLayout = new QHBoxLayout();
        btnLayout->setSpacing(20);
        btnLayout->setObjectName("btnLayout");
        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        btnLayout->addItem(horizontalSpacer);

        cancelBtn = new QPushButton(WifiConfigDialog);
        cancelBtn->setObjectName("cancelBtn");
        cancelBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        btnLayout->addWidget(cancelBtn);

        okBtn = new QPushButton(WifiConfigDialog);
        okBtn->setObjectName("okBtn");
        okBtn->setFocusPolicy(Qt::FocusPolicy::NoFocus);

        btnLayout->addWidget(okBtn);


        verticalLayout->addLayout(btnLayout);

        verticalSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(verticalSpacer);


        retranslateUi(WifiConfigDialog);

        QMetaObject::connectSlotsByName(WifiConfigDialog);
    } // setupUi

    void retranslateUi(QDialog *WifiConfigDialog)
    {
        WifiConfigDialog->setWindowTitle(QCoreApplication::translate("WifiConfigDialog", "Wi-Fi \351\205\215\347\275\256", nullptr));
        titleLabel->setText(QCoreApplication::translate("WifiConfigDialog", "Wi-Fi \351\205\215\347\275\256", nullptr));
        prioLabel->setText(QCoreApplication::translate("WifiConfigDialog", "\347\275\221\347\273\234\344\274\230\345\205\210\347\272\247", nullptr));
        pwdLabel->setText(QCoreApplication::translate("WifiConfigDialog", "Wi-Fi \345\257\206\347\240\201", nullptr));
        statusLabel->setText(QString());
        cancelBtn->setText(QCoreApplication::translate("WifiConfigDialog", "\345\217\226\346\266\210", nullptr));
        okBtn->setText(QCoreApplication::translate("WifiConfigDialog", "\347\241\256\345\256\232", nullptr));
    } // retranslateUi

};

namespace Ui {
    class WifiConfigDialog: public Ui_WifiConfigDialog {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIFICONFIGDIALOG_H
