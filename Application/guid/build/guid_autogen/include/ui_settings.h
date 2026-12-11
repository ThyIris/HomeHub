/********************************************************************************
** Form generated from reading UI file 'settings.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SETTINGS_H
#define UI_SETTINGS_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Settings
{
public:
    QGridLayout *mainGridLayout;
    QWidget *mainArea;
    QHBoxLayout *mainAreaLayout;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *backButton;
    QListWidget *navList;
    QStackedWidget *stackedWidget;
    QWidget *pageNetwork;
    QVBoxLayout *pageNetworkLayout;
    QLabel *networkTitleLabel;
    QFrame *currentCard;
    QHBoxLayout *currentCardLayout;
    QVBoxLayout *currentInfoLayout;
    QLabel *currentWifiTitle;
    QLabel *currentWifiName;
    QSpacerItem *currentSpacer;
    QLabel *currentStatusText;
    QHBoxLayout *wifiHeaderLayout;
    QLabel *wifiListTitle;
    QSpacerItem *wifiHeaderSpacer;
    QPushButton *scanButton;
    QListWidget *wifiList;
    QWidget *pageSound;
    QVBoxLayout *pageSoundLayout;
    QLabel *soundTitleLabel;
    QFrame *headphoneCard;
    QHBoxLayout *headphoneLayout;
    QLabel *headphoneLabel;
    QSlider *headphoneSlider;
    QLabel *headphoneValue;
    QFrame *speakerCard;
    QHBoxLayout *speakerLayout;
    QLabel *speakerLabel;
    QSlider *speakerSlider;
    QLabel *speakerValue;
    QSpacerItem *soundBottomSpacer;
    QWidget *pageBrightness;
    QVBoxLayout *pageBrightnessLayout;
    QLabel *brightnessTitleLabel;
    QFrame *autoCard;
    QHBoxLayout *autoLayout;
    QLabel *autoLabel;
    QSpacerItem *autoSpacer;
    QCheckBox *autoBrightnessCheck;
    QFrame *brightnessCard;
    QHBoxLayout *brightnessLayout;
    QLabel *brightnessLabel;
    QSlider *brightnessSlider;
    QLabel *brightnessValue;
    QSpacerItem *brightnessBottomSpacer;
    QFrame *overlayWidget;
    QGridLayout *overlayLayout;
    QFrame *dialogPanel;
    QVBoxLayout *dialogLayout;
    QLabel *dialogTitle;
    QLabel *dialogWifiName;
    QLineEdit *passwordEdit;
    QLabel *dialogStatusLabel;
    QSpacerItem *dialogSpacer;
    QHBoxLayout *dialogButtonLayout;
    QSpacerItem *dialogBtnLeftSpacer;
    QPushButton *cancelButton;
    QPushButton *connectButton;

    void setupUi(QDialog *Settings)
    {
        if (Settings->objectName().isEmpty())
            Settings->setObjectName("Settings");
        Settings->resize(1024, 600);
        Settings->setMinimumSize(QSize(1024, 600));
        Settings->setMaximumSize(QSize(1024, 600));
        Settings->setStyleSheet(QString::fromUtf8("/* ================= \344\270\273\347\252\227\345\217\243\350\203\214\346\231\257 ================= */\n"
"QWidget#Settings {\n"
"    background-color: #F0F2F5;\n"
"}\n"
"\n"
"/* ================= \345\267\246\344\276\247\346\240\217 ================= */\n"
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
"    background-color: rgba(255,255,255,25);\n"
"}\n"
"QPushButton#backButton:pressed {\n"
"    background-color: rgba(255,255,255,45);\n"
"}\n"
"\n"
"QListWidget#navList {\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    color: #B8C4D0;\n"
"    font-size: 15px;\n"
"}\n"
"QListWidget#navList::item {\n"
"    height: 52px;\n"
"    padding-left: 24px;\n"
"    border-left: 3px solid transparent;\n"
""
                        "}\n"
"QListWidget#navList::item:hover {\n"
"    background-color: rgba(255,255,255,15);\n"
"}\n"
"QListWidget#navList::item:selected {\n"
"    background-color: rgba(59,130,246,50);\n"
"    color: #FFFFFF;\n"
"    border-left: 3px solid #3B82F6;\n"
"}\n"
"\n"
"/* ================= \351\241\265\351\235\242\346\240\207\351\242\230 ================= */\n"
"QLabel#networkTitleLabel,\n"
"QLabel#soundTitleLabel,\n"
"QLabel#brightnessTitleLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: rgb(0, 0, 0);\n"
"}\n"
"\n"
"/* ================= \345\215\241\347\211\207\345\256\271\345\231\250 ================= */\n"
"QFrame#currentCard,\n"
"QFrame#headphoneCard,\n"
"QFrame#speakerCard,\n"
"QFrame#autoCard,\n"
"QFrame#brightnessCard {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"}\n"
"\n"
"/* ================= \347\275\221\347\273\234\351\241\265 ================= */\n"
"QLabel#currentWifiTitle {\n"
"    font-size: 18px;\n"
"    color: #667085;\n"
"}\n"
"QLabel#currentWifiName {"
                        "\n"
"    font-size: 18px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"}\n"
"QLabel#currentStatusText {\n"
"    font-size: 18px;\n"
"    color: #667085;\n"
"}\n"
"\n"
"QLabel#wifiListTitle {\n"
"    font-size: 18px;\n"
"    font-weight: bold;\n"
"    color: rgb(0, 0, 0);\n"
"}\n"
"\n"
"QPushButton#scanButton {\n"
"    background-color:rgb(64, 64, 64);\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 12px;\n"
"    padding: 6px 22px;\n"
"    margin-right:12px;\n"
"    font-size: 14px;\n"
"}\n"
"QPushButton#scanButton:hover {\n"
"    background-color: rgb(80, 80, 80);\n"
"}\n"
"\n"
"QListWidget#wifiList {\n"
"    background-color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 12px;\n"
"    outline: none;\n"
"    font-size: 15px;\n"
"    color: #1E2A38;\n"
"}\n"
"QListWidget#wifiList::item {\n"
"    height: 48px;\n"
"    padding-left: 20px;\n"
"    border-radius: 12px;\n"
"    border-bottom: 1px solid #F0F2F5;\n"
"}\n"
"QListWidget#wifiList::item:hover {\n"
"    border-radius:"
                        " 12px;\n"
"    background-color: #F5F7FA;\n"
"}\n"
"QListWidget#wifiList::item:selected {\n"
"    border-radius: 12px;\n"
"    background-color: #EBF2FE;\n"
"    color: #1E2A38;\n"
"}\n"
"\n"
"/* ================= \345\243\260\351\237\263 / \344\272\256\345\272\246\351\241\265 ================= */\n"
"QLabel#headphoneLabel,\n"
"QLabel#speakerLabel,\n"
"QLabel#brightnessLabel,\n"
"QLabel#autoLabel {\n"
"    font-size: 20px;\n"
"    color: #1E2A38;\n"
"}\n"
"QLabel#headphoneValue,\n"
"QLabel#speakerValue,\n"
"QLabel#brightnessValue {\n"
"    font-size: 20px;\n"
"    color: #667085;\n"
"}\n"
"\n"
"/* ================= \346\273\221\345\235\227 ================= */\n"
"QSlider {\n"
"    min-height: 24px;\n"
"}\n"
"QSlider::groove:horizontal {\n"
"    height: 8px;\n"
"    background: #E4E7EC;\n"
"    border-radius: 4px;\n"
"}\n"
"QSlider::sub-page:horizontal {\n"
"    background: #3B82F6;\n"
"    border-radius: 4px;\n"
"}\n"
"QSlider::add-page:horizontal {\n"
"    background: #E4E7EC;\n"
"    border-radius: 4px;\n"
""
                        "}\n"
"QSlider::handle:horizontal {\n"
"    width: 20px;\n"
"    height: 20px;\n"
"    margin: -8px 0;\n"
"    border-radius: 11px;\n"
"    background: #FFFFFF;\n"
"    border: 2px solid #3B82F6;\n"
"}\n"
"QSlider::groove:horizontal:disabled {\n"
"    background: #EEF0F3;\n"
"}\n"
"QSlider::sub-page:horizontal:disabled {\n"
"    background: #C7D3E6;\n"
"}\n"
"QSlider::handle:horizontal:disabled {\n"
"    border: 2px solid #C7D3E6;\n"
"}\n"
"\n"
"/* ================= \350\207\252\345\212\250\350\260\203\345\205\211\345\274\200\345\205\263 ================= */\n"
"QCheckBox#autoBrightnessCheck {\n"
"    spacing: 24px;\n"
"    color: #1E2A38;\n"
"    font-size: 15px;\n"
"}\n"
"QCheckBox#autoBrightnessCheck::indicator {\n"
"    width: 24px;\n"
"    height: 24px;\n"
"    border-radius: 12px;\n"
"    background-color: #D0D5DD;\n"
"}\n"
"QCheckBox#autoBrightnessCheck::indicator:checked {\n"
"    background-color: rgb(0, 228, 0);\n"
"}\n"
"\n"
"/* ================= \351\201\256\347\275\251 + \345\257\206\347\240\201\345"
                        "\257\271\350\257\235\346\241\206 ================= */\n"
"QFrame#overlayWidget {\n"
"    background-color: rgba(0,0,0,140);\n"
"}\n"
"QFrame#dialogPanel {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 16px;\n"
"}\n"
"QLabel#dialogTitle {\n"
"    font-size: 18px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"}\n"
"QLabel#dialogWifiName {\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"    color: #3B82F6;\n"
"}\n"
"QLineEdit#passwordEdit {\n"
"    border: 1px solid #D0D5DD;\n"
"    border-radius: 8px;\n"
"    padding: 8px 12px;\n"
"    font-size: 15px;\n"
"    min-height: 26px;\n"
"    background-color: #F9FAFB;\n"
"}\n"
"QLineEdit#passwordEdit:focus {\n"
"    border: 1px solid #3B82F6;\n"
"    background-color: #FFFFFF;\n"
"}\n"
"QLabel#dialogStatusLabel {\n"
"    font-size: 14px;\n"
"    color: #667085;\n"
"}\n"
"QPushButton#connectButton {\n"
"    background-color: #3B82F6;\n"
"    color: #FFFFFF;\n"
"    border: none;\n"
"    border-radius: 8px;\n"
"    padding: 8px 28px;\n"
"   "
                        " font-size: 15px;\n"
"    min-height: 22px;\n"
"}\n"
"QPushButton#connectButton:hover {\n"
"    background-color: #2563EB;\n"
"}\n"
"QPushButton#connectButton:disabled {\n"
"    background-color: #A9C4F5;\n"
"}\n"
"QPushButton#cancelButton {\n"
"    background-color: #F0F2F5;\n"
"    color: #1E2A38;\n"
"    border: none;\n"
"    border-radius: 8px;\n"
"    padding: 8px 28px;\n"
"    font-size: 15px;\n"
"    min-height: 22px;\n"
"}\n"
"QPushButton#cancelButton:hover {\n"
"    background-color: #E4E7EC;\n"
"}\n"
"QPushButton#cancelButton:disabled {\n"
"    color: #9AA5B4;\n"
"}\n"
""));
        mainGridLayout = new QGridLayout(Settings);
        mainGridLayout->setSpacing(0);
        mainGridLayout->setObjectName("mainGridLayout");
        mainGridLayout->setContentsMargins(0, 0, 0, 0);
        mainArea = new QWidget(Settings);
        mainArea->setObjectName("mainArea");
        mainAreaLayout = new QHBoxLayout(mainArea);
        mainAreaLayout->setSpacing(0);
        mainAreaLayout->setObjectName("mainAreaLayout");
        mainAreaLayout->setContentsMargins(0, 0, 0, 0);
        sideBar = new QFrame(mainArea);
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

        navList = new QListWidget(sideBar);
        new QListWidgetItem(navList);
        new QListWidgetItem(navList);
        new QListWidgetItem(navList);
        navList->setObjectName("navList");
        navList->setFrameShape(QFrame::Shape::NoFrame);
        navList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        navList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);

        sideBarLayout->addWidget(navList);


        mainAreaLayout->addWidget(sideBar);

        stackedWidget = new QStackedWidget(mainArea);
        stackedWidget->setObjectName("stackedWidget");
        pageNetwork = new QWidget();
        pageNetwork->setObjectName("pageNetwork");
        pageNetworkLayout = new QVBoxLayout(pageNetwork);
        pageNetworkLayout->setSpacing(16);
        pageNetworkLayout->setObjectName("pageNetworkLayout");
        pageNetworkLayout->setContentsMargins(32, 24, 32, 24);
        networkTitleLabel = new QLabel(pageNetwork);
        networkTitleLabel->setObjectName("networkTitleLabel");

        pageNetworkLayout->addWidget(networkTitleLabel);

        currentCard = new QFrame(pageNetwork);
        currentCard->setObjectName("currentCard");
        currentCard->setMinimumSize(QSize(0, 80));
        currentCard->setMaximumSize(QSize(16777215, 80));
        currentCardLayout = new QHBoxLayout(currentCard);
        currentCardLayout->setSpacing(12);
        currentCardLayout->setObjectName("currentCardLayout");
        currentCardLayout->setContentsMargins(20, 12, 20, 12);
        currentInfoLayout = new QVBoxLayout();
        currentInfoLayout->setSpacing(4);
        currentInfoLayout->setObjectName("currentInfoLayout");
        currentWifiTitle = new QLabel(currentCard);
        currentWifiTitle->setObjectName("currentWifiTitle");

        currentInfoLayout->addWidget(currentWifiTitle);

        currentWifiName = new QLabel(currentCard);
        currentWifiName->setObjectName("currentWifiName");

        currentInfoLayout->addWidget(currentWifiName);


        currentCardLayout->addLayout(currentInfoLayout);

        currentSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        currentCardLayout->addItem(currentSpacer);

        currentStatusText = new QLabel(currentCard);
        currentStatusText->setObjectName("currentStatusText");
        currentStatusText->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        currentCardLayout->addWidget(currentStatusText);


        pageNetworkLayout->addWidget(currentCard);

        wifiHeaderLayout = new QHBoxLayout();
        wifiHeaderLayout->setSpacing(8);
        wifiHeaderLayout->setObjectName("wifiHeaderLayout");
        wifiListTitle = new QLabel(pageNetwork);
        wifiListTitle->setObjectName("wifiListTitle");

        wifiHeaderLayout->addWidget(wifiListTitle);

        wifiHeaderSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        wifiHeaderLayout->addItem(wifiHeaderSpacer);

        scanButton = new QPushButton(pageNetwork);
        scanButton->setObjectName("scanButton");
        scanButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        wifiHeaderLayout->addWidget(scanButton);


        pageNetworkLayout->addLayout(wifiHeaderLayout);

        wifiList = new QListWidget(pageNetwork);
        wifiList->setObjectName("wifiList");
        wifiList->setFrameShape(QFrame::Shape::NoFrame);

        pageNetworkLayout->addWidget(wifiList);

        stackedWidget->addWidget(pageNetwork);
        pageSound = new QWidget();
        pageSound->setObjectName("pageSound");
        pageSoundLayout = new QVBoxLayout(pageSound);
        pageSoundLayout->setSpacing(20);
        pageSoundLayout->setObjectName("pageSoundLayout");
        pageSoundLayout->setContentsMargins(32, 24, 32, 24);
        soundTitleLabel = new QLabel(pageSound);
        soundTitleLabel->setObjectName("soundTitleLabel");

        pageSoundLayout->addWidget(soundTitleLabel);

        headphoneCard = new QFrame(pageSound);
        headphoneCard->setObjectName("headphoneCard");
        headphoneCard->setMinimumSize(QSize(0, 96));
        headphoneCard->setMaximumSize(QSize(16777215, 96));
        headphoneLayout = new QHBoxLayout(headphoneCard);
        headphoneLayout->setSpacing(20);
        headphoneLayout->setObjectName("headphoneLayout");
        headphoneLayout->setContentsMargins(24, 20, 24, 20);
        headphoneLabel = new QLabel(headphoneCard);
        headphoneLabel->setObjectName("headphoneLabel");
        headphoneLabel->setMinimumSize(QSize(110, 0));

        headphoneLayout->addWidget(headphoneLabel);

        headphoneSlider = new QSlider(headphoneCard);
        headphoneSlider->setObjectName("headphoneSlider");
        headphoneSlider->setMinimum(0);
        headphoneSlider->setMaximum(100);
        headphoneSlider->setValue(50);
        headphoneSlider->setOrientation(Qt::Orientation::Horizontal);

        headphoneLayout->addWidget(headphoneSlider);

        headphoneValue = new QLabel(headphoneCard);
        headphoneValue->setObjectName("headphoneValue");
        headphoneValue->setMinimumSize(QSize(48, 0));
        headphoneValue->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        headphoneLayout->addWidget(headphoneValue);


        pageSoundLayout->addWidget(headphoneCard);

        speakerCard = new QFrame(pageSound);
        speakerCard->setObjectName("speakerCard");
        speakerCard->setMinimumSize(QSize(0, 96));
        speakerCard->setMaximumSize(QSize(16777215, 96));
        speakerLayout = new QHBoxLayout(speakerCard);
        speakerLayout->setSpacing(20);
        speakerLayout->setObjectName("speakerLayout");
        speakerLayout->setContentsMargins(24, 20, 24, 20);
        speakerLabel = new QLabel(speakerCard);
        speakerLabel->setObjectName("speakerLabel");
        speakerLabel->setMinimumSize(QSize(110, 0));

        speakerLayout->addWidget(speakerLabel);

        speakerSlider = new QSlider(speakerCard);
        speakerSlider->setObjectName("speakerSlider");
        speakerSlider->setMinimum(0);
        speakerSlider->setMaximum(100);
        speakerSlider->setValue(50);
        speakerSlider->setOrientation(Qt::Orientation::Horizontal);

        speakerLayout->addWidget(speakerSlider);

        speakerValue = new QLabel(speakerCard);
        speakerValue->setObjectName("speakerValue");
        speakerValue->setMinimumSize(QSize(48, 0));
        speakerValue->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        speakerLayout->addWidget(speakerValue);


        pageSoundLayout->addWidget(speakerCard);

        soundBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        pageSoundLayout->addItem(soundBottomSpacer);

        stackedWidget->addWidget(pageSound);
        pageBrightness = new QWidget();
        pageBrightness->setObjectName("pageBrightness");
        pageBrightnessLayout = new QVBoxLayout(pageBrightness);
        pageBrightnessLayout->setSpacing(20);
        pageBrightnessLayout->setObjectName("pageBrightnessLayout");
        pageBrightnessLayout->setContentsMargins(32, 24, 32, 24);
        brightnessTitleLabel = new QLabel(pageBrightness);
        brightnessTitleLabel->setObjectName("brightnessTitleLabel");

        pageBrightnessLayout->addWidget(brightnessTitleLabel);

        autoCard = new QFrame(pageBrightness);
        autoCard->setObjectName("autoCard");
        autoCard->setMinimumSize(QSize(0, 80));
        autoCard->setMaximumSize(QSize(16777215, 80));
        autoLayout = new QHBoxLayout(autoCard);
        autoLayout->setSpacing(12);
        autoLayout->setObjectName("autoLayout");
        autoLayout->setContentsMargins(24, 16, 24, 16);
        autoLabel = new QLabel(autoCard);
        autoLabel->setObjectName("autoLabel");

        autoLayout->addWidget(autoLabel);

        autoSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        autoLayout->addItem(autoSpacer);

        autoBrightnessCheck = new QCheckBox(autoCard);
        autoBrightnessCheck->setObjectName("autoBrightnessCheck");
        autoBrightnessCheck->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        autoBrightnessCheck->setChecked(true);

        autoLayout->addWidget(autoBrightnessCheck);


        pageBrightnessLayout->addWidget(autoCard);

        brightnessCard = new QFrame(pageBrightness);
        brightnessCard->setObjectName("brightnessCard");
        brightnessCard->setMinimumSize(QSize(0, 80));
        brightnessCard->setMaximumSize(QSize(16777215, 80));
        brightnessLayout = new QHBoxLayout(brightnessCard);
        brightnessLayout->setSpacing(20);
        brightnessLayout->setObjectName("brightnessLayout");
        brightnessLayout->setContentsMargins(24, 16, 24, 16);
        brightnessLabel = new QLabel(brightnessCard);
        brightnessLabel->setObjectName("brightnessLabel");
        brightnessLabel->setMinimumSize(QSize(110, 0));

        brightnessLayout->addWidget(brightnessLabel);

        brightnessSlider = new QSlider(brightnessCard);
        brightnessSlider->setObjectName("brightnessSlider");
        brightnessSlider->setEnabled(false);
        brightnessSlider->setMinimum(0);
        brightnessSlider->setMaximum(100);
        brightnessSlider->setValue(50);
        brightnessSlider->setOrientation(Qt::Orientation::Horizontal);

        brightnessLayout->addWidget(brightnessSlider);

        brightnessValue = new QLabel(brightnessCard);
        brightnessValue->setObjectName("brightnessValue");
        brightnessValue->setMinimumSize(QSize(48, 0));
        brightnessValue->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        brightnessLayout->addWidget(brightnessValue);


        pageBrightnessLayout->addWidget(brightnessCard);

        brightnessBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        pageBrightnessLayout->addItem(brightnessBottomSpacer);

        stackedWidget->addWidget(pageBrightness);

        mainAreaLayout->addWidget(stackedWidget);


        mainGridLayout->addWidget(mainArea, 0, 0, 1, 1);

        overlayWidget = new QFrame(Settings);
        overlayWidget->setObjectName("overlayWidget");
        overlayWidget->setVisible(false);
        overlayLayout = new QGridLayout(overlayWidget);
        overlayLayout->setObjectName("overlayLayout");
        dialogPanel = new QFrame(overlayWidget);
        dialogPanel->setObjectName("dialogPanel");
        dialogPanel->setMinimumSize(QSize(420, 280));
        dialogPanel->setMaximumSize(QSize(420, 280));
        dialogLayout = new QVBoxLayout(dialogPanel);
        dialogLayout->setSpacing(12);
        dialogLayout->setObjectName("dialogLayout");
        dialogLayout->setContentsMargins(28, 24, 28, 24);
        dialogTitle = new QLabel(dialogPanel);
        dialogTitle->setObjectName("dialogTitle");

        dialogLayout->addWidget(dialogTitle);

        dialogWifiName = new QLabel(dialogPanel);
        dialogWifiName->setObjectName("dialogWifiName");

        dialogLayout->addWidget(dialogWifiName);

        passwordEdit = new QLineEdit(dialogPanel);
        passwordEdit->setObjectName("passwordEdit");
        passwordEdit->setEchoMode(QLineEdit::EchoMode::Password);

        dialogLayout->addWidget(passwordEdit);

        dialogStatusLabel = new QLabel(dialogPanel);
        dialogStatusLabel->setObjectName("dialogStatusLabel");

        dialogLayout->addWidget(dialogStatusLabel);

        dialogSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        dialogLayout->addItem(dialogSpacer);

        dialogButtonLayout = new QHBoxLayout();
        dialogButtonLayout->setSpacing(12);
        dialogButtonLayout->setObjectName("dialogButtonLayout");
        dialogBtnLeftSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Minimum);

        dialogButtonLayout->addItem(dialogBtnLeftSpacer);

        cancelButton = new QPushButton(dialogPanel);
        cancelButton->setObjectName("cancelButton");
        cancelButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        dialogButtonLayout->addWidget(cancelButton);

        connectButton = new QPushButton(dialogPanel);
        connectButton->setObjectName("connectButton");
        connectButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));

        dialogButtonLayout->addWidget(connectButton);


        dialogLayout->addLayout(dialogButtonLayout);


        overlayLayout->addWidget(dialogPanel, 0, 0, 1, 1);


        mainGridLayout->addWidget(overlayWidget, 0, 0, 1, 1);


        retranslateUi(Settings);
        QObject::connect(navList, &QListWidget::currentRowChanged, stackedWidget, &QStackedWidget::setCurrentIndex);

        navList->setCurrentRow(-1);
        stackedWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(Settings);
    } // setupUi

    void retranslateUi(QDialog *Settings)
    {
        Settings->setWindowTitle(QCoreApplication::translate("Settings", "Settings", nullptr));
        backButton->setText(QCoreApplication::translate("Settings", "\350\277\224\345\233\236", nullptr));

        const bool __sortingEnabled = navList->isSortingEnabled();
        navList->setSortingEnabled(false);
        QListWidgetItem *___qlistwidgetitem = navList->item(0);
        ___qlistwidgetitem->setText(QCoreApplication::translate("Settings", "\347\275\221\347\273\234", nullptr));
        QListWidgetItem *___qlistwidgetitem1 = navList->item(1);
        ___qlistwidgetitem1->setText(QCoreApplication::translate("Settings", "\345\243\260\351\237\263", nullptr));
        QListWidgetItem *___qlistwidgetitem2 = navList->item(2);
        ___qlistwidgetitem2->setText(QCoreApplication::translate("Settings", "\344\272\256\345\272\246", nullptr));
        navList->setSortingEnabled(__sortingEnabled);

        networkTitleLabel->setText(QCoreApplication::translate("Settings", "\347\275\221\347\273\234\351\205\215\347\275\256", nullptr));
        currentWifiTitle->setText(QCoreApplication::translate("Settings", "\345\275\223\345\211\215\347\275\221\347\273\234", nullptr));
        currentWifiName->setText(QCoreApplication::translate("Settings", "\346\234\252\350\277\236\346\216\245", nullptr));
        currentStatusText->setText(QCoreApplication::translate("Settings", "\346\234\252\350\277\236\346\216\245", nullptr));
        wifiListTitle->setText(QCoreApplication::translate("Settings", "\345\217\257\347\224\250\347\275\221\347\273\234", nullptr));
        scanButton->setText(QCoreApplication::translate("Settings", "\346\211\253\346\217\217", nullptr));
        soundTitleLabel->setText(QCoreApplication::translate("Settings", "\345\243\260\351\237\263", nullptr));
        headphoneLabel->setText(QCoreApplication::translate("Settings", " \350\200\263\346\234\272\351\237\263\351\207\217", nullptr));
        headphoneValue->setText(QCoreApplication::translate("Settings", "50%", nullptr));
        speakerLabel->setText(QCoreApplication::translate("Settings", " \345\226\207\345\217\255\351\237\263\351\207\217", nullptr));
        speakerValue->setText(QCoreApplication::translate("Settings", "50%", nullptr));
        brightnessTitleLabel->setText(QCoreApplication::translate("Settings", "\344\272\256\345\272\246", nullptr));
        autoLabel->setText(QCoreApplication::translate("Settings", " \350\207\252\345\212\250\350\260\203\345\205\211", nullptr));
        autoBrightnessCheck->setText(QString());
        brightnessLabel->setText(QCoreApplication::translate("Settings", " \345\261\217\345\271\225\344\272\256\345\272\246", nullptr));
        brightnessValue->setText(QCoreApplication::translate("Settings", "60%", nullptr));
        dialogTitle->setText(QCoreApplication::translate("Settings", "\350\277\236\346\216\245\345\210\260 WiFi", nullptr));
        dialogWifiName->setText(QCoreApplication::translate("Settings", "Home-WiFi", nullptr));
        passwordEdit->setPlaceholderText(QCoreApplication::translate("Settings", "\350\257\267\350\276\223\345\205\245\345\257\206\347\240\201", nullptr));
        dialogStatusLabel->setText(QCoreApplication::translate("Settings", "\350\257\267\350\276\223\345\205\245\345\257\206\347\240\201", nullptr));
        cancelButton->setText(QCoreApplication::translate("Settings", "\345\217\226\346\266\210", nullptr));
        connectButton->setText(QCoreApplication::translate("Settings", "\350\277\236\346\216\245", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Settings: public Ui_Settings {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SETTINGS_H
