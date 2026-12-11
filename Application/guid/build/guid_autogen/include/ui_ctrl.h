/********************************************************************************
** Form generated from reading UI file 'ctrl.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_CTRL_H
#define UI_CTRL_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QVBoxLayout>

QT_BEGIN_NAMESPACE

class Ui_Ctrl
{
public:
    QVBoxLayout *verticalLayout_2;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer_4;
    QPushButton *backButton;
    QSpacerItem *horizontalSpacer_6;
    QLabel *pageTitleLabel;
    QSpacerItem *horizontalSpacer_7;
    QPushButton *backButton_2;
    QSpacerItem *verticalSpacer;
    QHBoxLayout *horizontalLayout_3;
    QSpacerItem *horizontalSpacer_2;
    QGridLayout *contentGrid;
    QFrame *cardVoice;
    QVBoxLayout *cardVoiceLayout;
    QLabel *voiceTitleLabel;
    QLabel *voiceDescLabel;
    QSpacerItem *voiceSpacer;
    QHBoxLayout *voiceCtrlLayout;
    QLabel *voiceStateLabel;
    QSpacerItem *voiceCtrlSpacer;
    QCheckBox *voiceSwitch;
    QFrame *cardSmoke;
    QVBoxLayout *verticalLayout;
    QLabel *smokeTitleLabel;
    QLabel *smokeDescLabel;
    QSpacerItem *smokeTopSpacer;
    QHBoxLayout *horizontalLayout_2;
    QSpacerItem *horizontalSpacer_5;
    QLabel *smokeValueLabel;
    QSpacerItem *horizontalSpacer;
    QSlider *smokeSlider;
    QFrame *cardBuzzer;
    QVBoxLayout *cardBuzzerLayout;
    QLabel *buzzerTitleLabel;
    QLabel *buzzerDescLabel;
    QSpacerItem *buzzerTopSpacer;
    QGridLayout *buzzerGrid;
    QLabel *buzzerIntervalLabel;
    QComboBox *comboBuzzerInterval;
    QLabel *buzzerCountLabel;
    QComboBox *comboBuzzerCount;
    QFrame *cardLight;
    QVBoxLayout *cardLightLayout;
    QLabel *lightTitleLabel;
    QLabel *lightDescLabel;
    QSpacerItem *lightSpacer;
    QHBoxLayout *lightCtrlLayout;
    QLabel *lightStateLabel;
    QSpacerItem *lightCtrlSpacer;
    QCheckBox *lightSwitch;
    QSpacerItem *horizontalSpacer_3;

    void setupUi(QDialog *Ctrl)
    {
        if (Ctrl->objectName().isEmpty())
            Ctrl->setObjectName("Ctrl");
        Ctrl->resize(1024, 600);
        Ctrl->setMinimumSize(QSize(1024, 600));
        Ctrl->setMaximumSize(QSize(1024, 600));
        Ctrl->setStyleSheet(QString::fromUtf8("/* ================= \346\225\264\344\275\223\350\203\214\346\231\257 ================= */\n"
"QDialog#Ctrl {\n"
"    background-color: rgb(240, 240, 240);\n"
"}\n"
"\n"
"/* ================= \350\277\224\345\233\236\346\214\211\351\222\256 ================= */\n"
"QPushButton#backButton {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    padding-left: 16px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton#backButton:hover { color: rgb(80, 80, 80); }\n"
"QPushButton#backButton:pressed { color: rgb(100, 100, 100);}\n"
"\n"
"QPushButton#backButton_2 {\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"    border: none;\n"
"    border-radius: 10px;\n"
"    padding-left: 16px;\n"
"    text-align: left;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"\n"
"/* ================= \351\241\265\351\235\242\346\240\207\351\242\230 ================= */\n"
"QLabel#pageTitleLabel {\n"
""
                        "    font-size: 26px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \345\215\241\347\211\207\357\274\210\351\200\232\350\277\207\345\212\250\346\200\201\345\261\236\346\200\247 card=\"true\" \345\214\271\351\205\215\357\274\211 ================= */\n"
"QFrame[card=\"true\"] {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 16px;\n"
"}\n"
"\n"
"QLabel[cardTitle=\"true\"] {\n"
"    font-size: 22px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}\n"
"\n"
"QLabel[cardDesc=\"true\"] {\n"
"    font-size: 16px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}\n"
"\n"
"QLabel[cardState=\"true\"] {\n"
"    font-size: 16px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \347\203\237\351\233\276\351\230\210\345\200\274\345\244\247\345\217\267\346\225\260\345\200\274 ================= */\n"
"QLabel#smokeValueLabel {\n"
"    font-size: 42px;"
                        "\n"
"    font-weight: bold;\n"
"    color: #3B82F6;\n"
"    background: transparent;\n"
"}\n"
"\n"
"/* ================= \345\274\200\345\205\263\357\274\210QCheckBox \345\212\250\346\200\201\345\261\236\346\200\247 switch=\"true\"\357\274\211 ================= */\n"
"QCheckBox[switch=\"true\"] {\n"
"    spacing: 0;\n"
"}\n"
"QCheckBox[switch=\"true\"]::indicator {\n"
"    width: 32px;\n"
"    height: 32px;\n"
"    border-radius: 16px;\n"
"    background-color: #D0D5DD;\n"
"}\n"
"QCheckBox[switch=\"true\"]::indicator:checked {\n"
"    background-color: #3B82F6;\n"
"}\n"
"\n"
"/* ================= \344\270\213\346\213\211\346\241\206 ================= */\n"
"QComboBox {\n"
"    background-color: #F5F7FA;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    padding: 6px 12px;\n"
"    font-size: 14px;\n"
"    color: #1E2A38;\n"
"    min-height: 28px;\n"
"    min-width: 120px;\n"
"}\n"
"QComboBox:hover { border: 1px solid #3B82F6; }\n"
"QComboBox::drop-down {\n"
"    border: none;\n"
"    width: "
                        "28px;\n"
"}\n"
"QComboBox::down-arrow {\n"
"    border-image: url(:/pics/Icons/pics/Icons/down.png);/*\n"
"    border-left: 5px solid transparent;\n"
"    border-right: 5px solid transparent;\n"
"    border-top: 6px solid #667085;\n"
"    width: 0;\n"
"    height: 0;\n"
"    margin-right: 10px;*/\n"
"}\n"
"QComboBox QAbstractItemView {\n"
"    background-color: #FFFFFF;\n"
"    border: 1px solid #E4E7EC;\n"
"    border-radius: 8px;\n"
"    selection-background-color: #EBF2FE;\n"
"    selection-color: #1E2A38;\n"
"    outline: none;\n"
"    padding: 4px;\n"
"}\n"
"\n"
"/* ================= \346\273\221\345\235\227 ================= */\n"
"QSlider { min-height: 20px; }\n"
"QSlider::groove:horizontal {\n"
"    height: 6px;\n"
"    background: #E4E7EC;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider::sub-page:horizontal {\n"
"    background: #3B82F6;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider::add-page:horizontal {\n"
"    background: #E4E7EC;\n"
"    border-radius: 3px;\n"
"}\n"
"QSlider::handle:horizontal {\n"
""
                        "    width: 16px;\n"
"    height: 20px;\n"
"    margin: -7px 0;\n"
"    border-radius: 10px;\n"
"    background: #FFFFFF;\n"
"    border: 2px solid #3B82F6;\n"
"}\n"
""));
        verticalLayout_2 = new QVBoxLayout(Ctrl);
        verticalLayout_2->setObjectName("verticalLayout_2");
        verticalLayout_2->setContentsMargins(-1, 18, -1, 24);
        horizontalLayout = new QHBoxLayout();
        horizontalLayout->setSpacing(16);
        horizontalLayout->setObjectName("horizontalLayout");
        horizontalSpacer_4 = new QSpacerItem(0, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_4);

        backButton = new QPushButton(Ctrl);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(80, 36));
        backButton->setMaximumSize(QSize(80, 36));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        QIcon icon;
        icon.addFile(QString::fromUtf8(":/pics/Icons/pics/Icons/videoplayer_back_icon_black.png"), QSize(), QIcon::Mode::Normal, QIcon::State::On);
        backButton->setIcon(icon);
        backButton->setIconSize(QSize(16, 16));

        horizontalLayout->addWidget(backButton);

        horizontalSpacer_6 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_6);

        pageTitleLabel = new QLabel(Ctrl);
        pageTitleLabel->setObjectName("pageTitleLabel");

        horizontalLayout->addWidget(pageTitleLabel);

        horizontalSpacer_7 = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_7);

        backButton_2 = new QPushButton(Ctrl);
        backButton_2->setObjectName("backButton_2");
        backButton_2->setMinimumSize(QSize(80, 36));
        backButton_2->setMaximumSize(QSize(80, 36));
        backButton_2->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        backButton_2->setIconSize(QSize(16, 16));

        horizontalLayout->addWidget(backButton_2);


        verticalLayout_2->addLayout(horizontalLayout);

        verticalSpacer = new QSpacerItem(20, 13, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);

        verticalLayout_2->addItem(verticalSpacer);

        horizontalLayout_3 = new QHBoxLayout();
        horizontalLayout_3->setObjectName("horizontalLayout_3");
        horizontalSpacer_2 = new QSpacerItem(20, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_2);

        contentGrid = new QGridLayout();
        contentGrid->setSpacing(20);
        contentGrid->setObjectName("contentGrid");
        cardVoice = new QFrame(Ctrl);
        cardVoice->setObjectName("cardVoice");
        QSizePolicy sizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(cardVoice->sizePolicy().hasHeightForWidth());
        cardVoice->setSizePolicy(sizePolicy);
        cardVoice->setProperty("card", QVariant(true));
        cardVoiceLayout = new QVBoxLayout(cardVoice);
        cardVoiceLayout->setSpacing(6);
        cardVoiceLayout->setObjectName("cardVoiceLayout");
        cardVoiceLayout->setContentsMargins(22, 20, 22, 20);
        voiceTitleLabel = new QLabel(cardVoice);
        voiceTitleLabel->setObjectName("voiceTitleLabel");
        voiceTitleLabel->setProperty("cardTitle", QVariant(true));

        cardVoiceLayout->addWidget(voiceTitleLabel);

        voiceDescLabel = new QLabel(cardVoice);
        voiceDescLabel->setObjectName("voiceDescLabel");
        voiceDescLabel->setProperty("cardDesc", QVariant(true));

        cardVoiceLayout->addWidget(voiceDescLabel);

        voiceSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        cardVoiceLayout->addItem(voiceSpacer);

        voiceCtrlLayout = new QHBoxLayout();
        voiceCtrlLayout->setSpacing(12);
        voiceCtrlLayout->setObjectName("voiceCtrlLayout");
        voiceStateLabel = new QLabel(cardVoice);
        voiceStateLabel->setObjectName("voiceStateLabel");
        voiceStateLabel->setProperty("cardState", QVariant(true));

        voiceCtrlLayout->addWidget(voiceStateLabel);

        voiceCtrlSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        voiceCtrlLayout->addItem(voiceCtrlSpacer);

        voiceSwitch = new QCheckBox(cardVoice);
        voiceSwitch->setObjectName("voiceSwitch");
        voiceSwitch->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        voiceSwitch->setChecked(true);
        voiceSwitch->setProperty("switch", QVariant(true));

        voiceCtrlLayout->addWidget(voiceSwitch);


        cardVoiceLayout->addLayout(voiceCtrlLayout);


        contentGrid->addWidget(cardVoice, 1, 1, 1, 1);

        cardSmoke = new QFrame(Ctrl);
        cardSmoke->setObjectName("cardSmoke");
        sizePolicy.setHeightForWidth(cardSmoke->sizePolicy().hasHeightForWidth());
        cardSmoke->setSizePolicy(sizePolicy);
        cardSmoke->setProperty("card", QVariant(true));
        verticalLayout = new QVBoxLayout(cardSmoke);
        verticalLayout->setSpacing(6);
        verticalLayout->setObjectName("verticalLayout");
        verticalLayout->setContentsMargins(22, 20, 22, 20);
        smokeTitleLabel = new QLabel(cardSmoke);
        smokeTitleLabel->setObjectName("smokeTitleLabel");
        smokeTitleLabel->setProperty("cardTitle", QVariant(true));

        verticalLayout->addWidget(smokeTitleLabel);

        smokeDescLabel = new QLabel(cardSmoke);
        smokeDescLabel->setObjectName("smokeDescLabel");
        smokeDescLabel->setProperty("cardDesc", QVariant(true));

        verticalLayout->addWidget(smokeDescLabel);

        smokeTopSpacer = new QSpacerItem(20, 10, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(smokeTopSpacer);

        horizontalLayout_2 = new QHBoxLayout();
        horizontalLayout_2->setObjectName("horizontalLayout_2");
        horizontalSpacer_5 = new QSpacerItem(8, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer_5);

        smokeValueLabel = new QLabel(cardSmoke);
        smokeValueLabel->setObjectName("smokeValueLabel");
        smokeValueLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        horizontalLayout_2->addWidget(smokeValueLabel);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        horizontalLayout_2->addItem(horizontalSpacer);


        verticalLayout->addLayout(horizontalLayout_2);

        smokeSlider = new QSlider(cardSmoke);
        smokeSlider->setObjectName("smokeSlider");
        smokeSlider->setMinimum(0);
        smokeSlider->setMaximum(100);
        smokeSlider->setValue(50);
        smokeSlider->setOrientation(Qt::Orientation::Horizontal);

        verticalLayout->addWidget(smokeSlider);


        contentGrid->addWidget(cardSmoke, 0, 1, 1, 1);

        cardBuzzer = new QFrame(Ctrl);
        cardBuzzer->setObjectName("cardBuzzer");
        sizePolicy.setHeightForWidth(cardBuzzer->sizePolicy().hasHeightForWidth());
        cardBuzzer->setSizePolicy(sizePolicy);
        cardBuzzer->setProperty("card", QVariant(true));
        cardBuzzerLayout = new QVBoxLayout(cardBuzzer);
        cardBuzzerLayout->setSpacing(6);
        cardBuzzerLayout->setObjectName("cardBuzzerLayout");
        cardBuzzerLayout->setContentsMargins(22, 20, 22, 20);
        buzzerTitleLabel = new QLabel(cardBuzzer);
        buzzerTitleLabel->setObjectName("buzzerTitleLabel");
        buzzerTitleLabel->setProperty("cardTitle", QVariant(true));

        cardBuzzerLayout->addWidget(buzzerTitleLabel);

        buzzerDescLabel = new QLabel(cardBuzzer);
        buzzerDescLabel->setObjectName("buzzerDescLabel");
        buzzerDescLabel->setProperty("cardDesc", QVariant(true));

        cardBuzzerLayout->addWidget(buzzerDescLabel);

        buzzerTopSpacer = new QSpacerItem(20, 10, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        cardBuzzerLayout->addItem(buzzerTopSpacer);

        buzzerGrid = new QGridLayout();
        buzzerGrid->setObjectName("buzzerGrid");
        buzzerGrid->setHorizontalSpacing(12);
        buzzerGrid->setVerticalSpacing(10);
        buzzerIntervalLabel = new QLabel(cardBuzzer);
        buzzerIntervalLabel->setObjectName("buzzerIntervalLabel");
        buzzerIntervalLabel->setProperty("cardState", QVariant(true));

        buzzerGrid->addWidget(buzzerIntervalLabel, 0, 0, 1, 1);

        comboBuzzerInterval = new QComboBox(cardBuzzer);
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->addItem(QString());
        comboBuzzerInterval->setObjectName("comboBuzzerInterval");
        comboBuzzerInterval->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        buzzerGrid->addWidget(comboBuzzerInterval, 0, 1, 1, 1);

        buzzerCountLabel = new QLabel(cardBuzzer);
        buzzerCountLabel->setObjectName("buzzerCountLabel");
        buzzerCountLabel->setProperty("cardState", QVariant(true));

        buzzerGrid->addWidget(buzzerCountLabel, 1, 0, 1, 1);

        comboBuzzerCount = new QComboBox(cardBuzzer);
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->addItem(QString());
        comboBuzzerCount->setObjectName("comboBuzzerCount");
        comboBuzzerCount->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        buzzerGrid->addWidget(comboBuzzerCount, 1, 1, 1, 1);


        cardBuzzerLayout->addLayout(buzzerGrid);


        contentGrid->addWidget(cardBuzzer, 0, 0, 1, 1);

        cardLight = new QFrame(Ctrl);
        cardLight->setObjectName("cardLight");
        sizePolicy.setHeightForWidth(cardLight->sizePolicy().hasHeightForWidth());
        cardLight->setSizePolicy(sizePolicy);
        cardLight->setProperty("card", QVariant(true));
        cardLightLayout = new QVBoxLayout(cardLight);
        cardLightLayout->setSpacing(6);
        cardLightLayout->setObjectName("cardLightLayout");
        cardLightLayout->setContentsMargins(22, 20, 22, 20);
        lightTitleLabel = new QLabel(cardLight);
        lightTitleLabel->setObjectName("lightTitleLabel");
        lightTitleLabel->setProperty("cardTitle", QVariant(true));

        cardLightLayout->addWidget(lightTitleLabel);

        lightDescLabel = new QLabel(cardLight);
        lightDescLabel->setObjectName("lightDescLabel");
        lightDescLabel->setProperty("cardDesc", QVariant(true));

        cardLightLayout->addWidget(lightDescLabel);

        lightSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        cardLightLayout->addItem(lightSpacer);

        lightCtrlLayout = new QHBoxLayout();
        lightCtrlLayout->setSpacing(12);
        lightCtrlLayout->setObjectName("lightCtrlLayout");
        lightStateLabel = new QLabel(cardLight);
        lightStateLabel->setObjectName("lightStateLabel");
        lightStateLabel->setProperty("cardState", QVariant(true));

        lightCtrlLayout->addWidget(lightStateLabel);

        lightCtrlSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        lightCtrlLayout->addItem(lightCtrlSpacer);

        lightSwitch = new QCheckBox(cardLight);
        lightSwitch->setObjectName("lightSwitch");
        lightSwitch->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        lightSwitch->setProperty("switch", QVariant(true));

        lightCtrlLayout->addWidget(lightSwitch);


        cardLightLayout->addLayout(lightCtrlLayout);


        contentGrid->addWidget(cardLight, 1, 0, 1, 1);


        horizontalLayout_3->addLayout(contentGrid);

        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Minimum);

        horizontalLayout_3->addItem(horizontalSpacer_3);


        verticalLayout_2->addLayout(horizontalLayout_3);


        retranslateUi(Ctrl);

        comboBuzzerInterval->setCurrentIndex(2);
        comboBuzzerCount->setCurrentIndex(3);


        QMetaObject::connectSlotsByName(Ctrl);
    } // setupUi

    void retranslateUi(QDialog *Ctrl)
    {
        Ctrl->setWindowTitle(QCoreApplication::translate("Ctrl", "\346\216\247\345\210\266", nullptr));
        backButton->setText(QCoreApplication::translate("Ctrl", "\350\277\224\345\233\236", nullptr));
        pageTitleLabel->setText(QCoreApplication::translate("Ctrl", "\350\256\276 \345\244\207 \346\216\247 \345\210\266", nullptr));
        backButton_2->setText(QString());
        voiceTitleLabel->setText(QCoreApplication::translate("Ctrl", "\350\257\255\351\237\263\350\257\206\345\210\253", nullptr));
        voiceDescLabel->setText(QCoreApplication::translate("Ctrl", "\345\274\200\345\220\257\346\210\226\345\205\263\351\227\255\350\257\255\351\237\263\350\257\206\345\210\253\346\250\241\345\235\227", nullptr));
        voiceStateLabel->setText(QCoreApplication::translate("Ctrl", "\345\267\262\345\205\263\351\227\255", nullptr));
        voiceSwitch->setText(QString());
        smokeTitleLabel->setText(QCoreApplication::translate("Ctrl", "\347\203\237\351\233\276\346\212\245\350\255\246\351\230\210\345\200\274", nullptr));
        smokeDescLabel->setText(QCoreApplication::translate("Ctrl", "\344\275\216\344\272\216\350\257\245\351\230\210\345\200\274\346\227\266\344\270\215\350\247\246\345\217\221\346\212\245\350\255\246", nullptr));
        smokeValueLabel->setText(QCoreApplication::translate("Ctrl", "50 %", nullptr));
        buzzerTitleLabel->setText(QCoreApplication::translate("Ctrl", "\350\234\202\351\270\243\345\231\250\346\212\245\350\255\246", nullptr));
        buzzerDescLabel->setText(QCoreApplication::translate("Ctrl", "\346\212\245\350\255\246\346\227\266\347\232\204\351\270\243\345\217\253\351\227\264\351\232\224\344\270\216\346\254\241\346\225\260", nullptr));
        buzzerIntervalLabel->setText(QCoreApplication::translate("Ctrl", "\351\270\243\345\217\253\351\227\264\351\232\224 (ms)", nullptr));
        comboBuzzerInterval->setItemText(0, QCoreApplication::translate("Ctrl", "100", nullptr));
        comboBuzzerInterval->setItemText(1, QCoreApplication::translate("Ctrl", "200", nullptr));
        comboBuzzerInterval->setItemText(2, QCoreApplication::translate("Ctrl", "500", nullptr));
        comboBuzzerInterval->setItemText(3, QCoreApplication::translate("Ctrl", "1000", nullptr));
        comboBuzzerInterval->setItemText(4, QCoreApplication::translate("Ctrl", "2000", nullptr));
        comboBuzzerInterval->setItemText(5, QCoreApplication::translate("Ctrl", "3000", nullptr));

        buzzerCountLabel->setText(QCoreApplication::translate("Ctrl", "\351\270\243\345\217\253\346\254\241\346\225\260", nullptr));
        comboBuzzerCount->setItemText(0, QCoreApplication::translate("Ctrl", "0", nullptr));
        comboBuzzerCount->setItemText(1, QCoreApplication::translate("Ctrl", "1", nullptr));
        comboBuzzerCount->setItemText(2, QCoreApplication::translate("Ctrl", "2", nullptr));
        comboBuzzerCount->setItemText(3, QCoreApplication::translate("Ctrl", "3", nullptr));
        comboBuzzerCount->setItemText(4, QCoreApplication::translate("Ctrl", "4", nullptr));
        comboBuzzerCount->setItemText(5, QCoreApplication::translate("Ctrl", "5", nullptr));

        comboBuzzerCount->setCurrentText(QCoreApplication::translate("Ctrl", "3", nullptr));
        lightTitleLabel->setText(QCoreApplication::translate("Ctrl", "\347\201\257\345\270\246\346\216\247\345\210\266", nullptr));
        lightDescLabel->setText(QCoreApplication::translate("Ctrl", "\345\274\200\345\220\257\346\210\226\345\205\263\351\227\255\350\256\276\345\244\207\347\201\257\345\270\246", nullptr));
        lightStateLabel->setText(QCoreApplication::translate("Ctrl", "\345\267\262\345\205\263\351\227\255", nullptr));
        lightSwitch->setText(QString());
    } // retranslateUi

};

namespace Ui {
    class Ctrl: public Ui_Ctrl {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_CTRL_H
