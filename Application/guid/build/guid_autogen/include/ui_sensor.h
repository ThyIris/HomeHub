/********************************************************************************
** Form generated from reading UI file 'sensor.ui'
**
** Created by: Qt User Interface Compiler version 6.8.4
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_SENSOR_H
#define UI_SENSOR_H

#include <QtCore/QVariant>
#include <QtGui/QIcon>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFrame>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QListWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStackedWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Sensor
{
public:
    QHBoxLayout *mainLayout;
    QFrame *sideBar;
    QVBoxLayout *sideBarLayout;
    QPushButton *backButton;
    QListWidget *navList;
    QStackedWidget *stackedWidget;
    QWidget *pageGauge;
    QVBoxLayout *pageGaugeLayout;
    QLabel *gaugeTitleLabel;
    QSpacerItem *verticalSpacer_4;
    QHBoxLayout *gaugeCenterLayout;
    QSpacerItem *gaugeLeftSpacer;
    QGridLayout *gaugeGrid;
    QFrame *cardHumidity;
    QVBoxLayout *cardHumidityLayout;
    QLabel *humidityNameLabel;
    QLabel *humidityValueLabel;
    QLabel *humidityUnitLabel;
    QFrame *cardLight;
    QVBoxLayout *cardLightLayout;
    QLabel *lightNameLabel;
    QLabel *lightValueLabel;
    QLabel *lightUnitLabel;
    QFrame *cardTemp;
    QVBoxLayout *cardTempLayout;
    QLabel *tempNameLabel;
    QLabel *tempValueLabel;
    QLabel *tempUnitLabel;
    QFrame *cardSmoke;
    QVBoxLayout *cardSmokeLayout;
    QLabel *smokeNameLabel;
    QLabel *smokeValueLabel;
    QLabel *smokeUnitLabel;
    QSpacerItem *gaugeRightSpacer;
    QSpacerItem *verticalSpacer_3;
    QWidget *pageChart;
    QVBoxLayout *pageChartLayout;
    QLabel *chartTitleLabel;
    QGridLayout *chartGrid;
    QFrame *chartTempContainer;
    QVBoxLayout *chartTempLayout;
    QLabel *chartTempPlaceholder;
    QFrame *chartHumidityContainer;
    QVBoxLayout *chartHumidityLayout;
    QLabel *chartHumidityPlaceholder;
    QFrame *chartLightContainer;
    QVBoxLayout *chartLightLayout;
    QLabel *chartLightPlaceholder;
    QFrame *chartSmokeContainer;
    QVBoxLayout *chartSmokeLayout;
    QLabel *chartSmokePlaceholder;
    QWidget *pageMotion;
    QVBoxLayout *pageMotionLayout;
    QLabel *motionTitleLabel;
    QHBoxLayout *motionCardsLayout;
    QFrame *accelCard;
    QVBoxLayout *accelCardLayout;
    QLabel *accelCardTitle;
    QSpacerItem *verticalSpacer;
    QGridLayout *accelGrid;
    QLabel *accelXNameLabel;
    QLabel *accelXValueLabel;
    QLabel *accelYNameLabel;
    QLabel *accelYValueLabel;
    QLabel *accelZNameLabel;
    QLabel *accelZValueLabel;
    QFrame *gyroCard;
    QVBoxLayout *gyroCardLayout;
    QLabel *gyroCardTitle;
    QSpacerItem *verticalSpacer_2;
    QGridLayout *gyroGrid;
    QLabel *gyroZValueLabel;
    QLabel *gyroXNameLabel;
    QLabel *gyroYValueLabel;
    QLabel *gyroZNameLabel;
    QLabel *gyroXValueLabel;
    QLabel *gyroYNameLabel;
    QSpacerItem *motionBottomSpacer;

    void setupUi(QDialog *Sensor)
    {
        if (Sensor->objectName().isEmpty())
            Sensor->setObjectName("Sensor");
        Sensor->resize(1024, 600);
        Sensor->setMinimumSize(QSize(1024, 600));
        Sensor->setMaximumSize(QSize(1024, 600));
        Sensor->setStyleSheet(QString::fromUtf8("QDialog {\n"
"    background-color: #F0F2F5;\n"
"}"));
        mainLayout = new QHBoxLayout(Sensor);
        mainLayout->setSpacing(0);
        mainLayout->setObjectName("mainLayout");
        mainLayout->setContentsMargins(0, 0, 0, 0);
        sideBar = new QFrame(Sensor);
        sideBar->setObjectName("sideBar");
        sideBar->setMinimumSize(QSize(180, 0));
        sideBar->setMaximumSize(QSize(220, 16777215));
        sideBar->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #1E2A38;\n"
"    border: none;\n"
"}"));
        sideBar->setFrameShape(QFrame::Shape::NoFrame);
        sideBarLayout = new QVBoxLayout(sideBar);
        sideBarLayout->setSpacing(8);
        sideBarLayout->setObjectName("sideBarLayout");
        sideBarLayout->setContentsMargins(0, 12, 0, 12);
        backButton = new QPushButton(sideBar);
        backButton->setObjectName("backButton");
        backButton->setMinimumSize(QSize(0, 48));
        backButton->setMaximumSize(QSize(16777215, 48));
        backButton->setCursor(QCursor(Qt::CursorShape::PointingHandCursor));
        backButton->setStyleSheet(QString::fromUtf8("QPushButton {\n"
"    color: #FFFFFF;\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    text-align: left;\n"
"    padding-left: 20px;\n"
"    font-size: 16px;\n"
"    font-weight: bold;\n"
"}\n"
"QPushButton:hover {\n"
"    background-color: rgba(255,255,255,25);\n"
"}\n"
"QPushButton:pressed {\n"
"    background-color: rgba(255,255,255,45);\n"
"}"));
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
        navList->setStyleSheet(QString::fromUtf8("QListWidget {\n"
"    background-color: transparent;\n"
"    border: none;\n"
"    outline: none;\n"
"    color: #B8C4D0;\n"
"    font-size: 15px;\n"
"}\n"
"QListWidget::item {\n"
"    height: 52px;\n"
"    padding-left: 24px;\n"
"    border-left: 3px solid transparent;\n"
"}\n"
"QListWidget::item:hover {\n"
"    background-color: rgba(255,255,255,15);\n"
"}\n"
"QListWidget::item:selected {\n"
"    background-color: rgba(59,130,246,50);\n"
"    color: #FFFFFF;\n"
"    border-left: 3px solid #3B82F6;\n"
"}"));
        navList->setFrameShape(QFrame::Shape::NoFrame);
        navList->setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        navList->setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);

        sideBarLayout->addWidget(navList);


        mainLayout->addWidget(sideBar);

        stackedWidget = new QStackedWidget(Sensor);
        stackedWidget->setObjectName("stackedWidget");
        pageGauge = new QWidget();
        pageGauge->setObjectName("pageGauge");
        pageGaugeLayout = new QVBoxLayout(pageGauge);
        pageGaugeLayout->setSpacing(16);
        pageGaugeLayout->setObjectName("pageGaugeLayout");
        pageGaugeLayout->setContentsMargins(32, 24, 32, 24);
        gaugeTitleLabel = new QLabel(pageGauge);
        gaugeTitleLabel->setObjectName("gaugeTitleLabel");
        gaugeTitleLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));

        pageGaugeLayout->addWidget(gaugeTitleLabel);

        verticalSpacer_4 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        pageGaugeLayout->addItem(verticalSpacer_4);

        gaugeCenterLayout = new QHBoxLayout();
        gaugeCenterLayout->setSpacing(0);
        gaugeCenterLayout->setObjectName("gaugeCenterLayout");
        gaugeLeftSpacer = new QSpacerItem(80, 20, QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Minimum);

        gaugeCenterLayout->addItem(gaugeLeftSpacer);

        gaugeGrid = new QGridLayout();
        gaugeGrid->setObjectName("gaugeGrid");
        gaugeGrid->setHorizontalSpacing(140);
        gaugeGrid->setVerticalSpacing(20);
        cardHumidity = new QFrame(pageGauge);
        cardHumidity->setObjectName("cardHumidity");
        cardHumidity->setMinimumSize(QSize(220, 220));
        cardHumidity->setMaximumSize(QSize(220, 220));
        cardHumidity->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 110px;\n"
"    border: 8px solid #3B82F6;\n"
"}"));
        cardHumidity->setFrameShape(QFrame::Shape::NoFrame);
        cardHumidityLayout = new QVBoxLayout(cardHumidity);
        cardHumidityLayout->setSpacing(2);
        cardHumidityLayout->setObjectName("cardHumidityLayout");
        cardHumidityLayout->setContentsMargins(24, 24, 24, 24);
        humidityNameLabel = new QLabel(cardHumidity);
        humidityNameLabel->setObjectName("humidityNameLabel");
        humidityNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));
        humidityNameLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardHumidityLayout->addWidget(humidityNameLabel);

        humidityValueLabel = new QLabel(cardHumidity);
        humidityValueLabel->setObjectName("humidityValueLabel");
        humidityValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 30px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        humidityValueLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardHumidityLayout->addWidget(humidityValueLabel);

        humidityUnitLabel = new QLabel(cardHumidity);
        humidityUnitLabel->setObjectName("humidityUnitLabel");
        humidityUnitLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        humidityUnitLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardHumidityLayout->addWidget(humidityUnitLabel);


        gaugeGrid->addWidget(cardHumidity, 0, 1, 1, 1);

        cardLight = new QFrame(pageGauge);
        cardLight->setObjectName("cardLight");
        cardLight->setMinimumSize(QSize(220, 220));
        cardLight->setMaximumSize(QSize(220, 220));
        cardLight->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 110px;\n"
"    border: 8px solid #F5B301;\n"
"}"));
        cardLight->setFrameShape(QFrame::Shape::NoFrame);
        cardLightLayout = new QVBoxLayout(cardLight);
        cardLightLayout->setSpacing(2);
        cardLightLayout->setObjectName("cardLightLayout");
        cardLightLayout->setContentsMargins(24, 24, 24, 24);
        lightNameLabel = new QLabel(cardLight);
        lightNameLabel->setObjectName("lightNameLabel");
        lightNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));
        lightNameLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardLightLayout->addWidget(lightNameLabel);

        lightValueLabel = new QLabel(cardLight);
        lightValueLabel->setObjectName("lightValueLabel");
        lightValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 30px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        lightValueLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardLightLayout->addWidget(lightValueLabel);

        lightUnitLabel = new QLabel(cardLight);
        lightUnitLabel->setObjectName("lightUnitLabel");
        lightUnitLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        lightUnitLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardLightLayout->addWidget(lightUnitLabel);


        gaugeGrid->addWidget(cardLight, 1, 0, 1, 1);

        cardTemp = new QFrame(pageGauge);
        cardTemp->setObjectName("cardTemp");
        cardTemp->setMinimumSize(QSize(220, 220));
        cardTemp->setMaximumSize(QSize(220, 220));
        cardTemp->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 110px;\n"
"    border: 8px solid #FF8A3D;\n"
"}"));
        cardTemp->setFrameShape(QFrame::Shape::NoFrame);
        cardTempLayout = new QVBoxLayout(cardTemp);
        cardTempLayout->setSpacing(2);
        cardTempLayout->setObjectName("cardTempLayout");
        cardTempLayout->setContentsMargins(24, 24, 24, 24);
        tempNameLabel = new QLabel(cardTemp);
        tempNameLabel->setObjectName("tempNameLabel");
        tempNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));
        tempNameLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardTempLayout->addWidget(tempNameLabel);

        tempValueLabel = new QLabel(cardTemp);
        tempValueLabel->setObjectName("tempValueLabel");
        tempValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 30px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        tempValueLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardTempLayout->addWidget(tempValueLabel);

        tempUnitLabel = new QLabel(cardTemp);
        tempUnitLabel->setObjectName("tempUnitLabel");
        tempUnitLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        tempUnitLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardTempLayout->addWidget(tempUnitLabel);


        gaugeGrid->addWidget(cardTemp, 0, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter|Qt::AlignmentFlag::AlignVCenter);

        cardSmoke = new QFrame(pageGauge);
        cardSmoke->setObjectName("cardSmoke");
        cardSmoke->setMinimumSize(QSize(220, 220));
        cardSmoke->setMaximumSize(QSize(220, 220));
        cardSmoke->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 110px;\n"
"    border: 8px solid #8B5CF6;\n"
"}"));
        cardSmoke->setFrameShape(QFrame::Shape::NoFrame);
        cardSmokeLayout = new QVBoxLayout(cardSmoke);
        cardSmokeLayout->setSpacing(2);
        cardSmokeLayout->setObjectName("cardSmokeLayout");
        cardSmokeLayout->setContentsMargins(24, 24, 24, 24);
        smokeNameLabel = new QLabel(cardSmoke);
        smokeNameLabel->setObjectName("smokeNameLabel");
        smokeNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));
        smokeNameLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardSmokeLayout->addWidget(smokeNameLabel);

        smokeValueLabel = new QLabel(cardSmoke);
        smokeValueLabel->setObjectName("smokeValueLabel");
        smokeValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 30px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        smokeValueLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardSmokeLayout->addWidget(smokeValueLabel);

        smokeUnitLabel = new QLabel(cardSmoke);
        smokeUnitLabel->setObjectName("smokeUnitLabel");
        smokeUnitLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 20px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        smokeUnitLabel->setAlignment(Qt::AlignmentFlag::AlignCenter);

        cardSmokeLayout->addWidget(smokeUnitLabel);


        gaugeGrid->addWidget(cardSmoke, 1, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter|Qt::AlignmentFlag::AlignVCenter);


        gaugeCenterLayout->addLayout(gaugeGrid);

        gaugeRightSpacer = new QSpacerItem(40, 20, QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Minimum);

        gaugeCenterLayout->addItem(gaugeRightSpacer);


        pageGaugeLayout->addLayout(gaugeCenterLayout);

        verticalSpacer_3 = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        pageGaugeLayout->addItem(verticalSpacer_3);

        stackedWidget->addWidget(pageGauge);
        pageChart = new QWidget();
        pageChart->setObjectName("pageChart");
        pageChartLayout = new QVBoxLayout(pageChart);
        pageChartLayout->setSpacing(16);
        pageChartLayout->setObjectName("pageChartLayout");
        pageChartLayout->setContentsMargins(32, 24, 32, 24);
        chartTitleLabel = new QLabel(pageChart);
        chartTitleLabel->setObjectName("chartTitleLabel");
        chartTitleLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));

        pageChartLayout->addWidget(chartTitleLabel);

        chartGrid = new QGridLayout();
        chartGrid->setSpacing(20);
        chartGrid->setObjectName("chartGrid");
        chartTempContainer = new QFrame(pageChart);
        chartTempContainer->setObjectName("chartTempContainer");
        QSizePolicy sizePolicy(QSizePolicy::Policy::Expanding, QSizePolicy::Policy::Expanding);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(chartTempContainer->sizePolicy().hasHeightForWidth());
        chartTempContainer->setSizePolicy(sizePolicy);
        chartTempContainer->setMinimumSize(QSize(0, 160));
        chartTempContainer->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"    border: 1px dashed #C7D3E6;\n"
"}"));
        chartTempContainer->setFrameShape(QFrame::Shape::NoFrame);
        chartTempLayout = new QVBoxLayout(chartTempContainer);
        chartTempLayout->setSpacing(8);
        chartTempLayout->setObjectName("chartTempLayout");
        chartTempLayout->setContentsMargins(20, 16, 20, 16);
        chartTempPlaceholder = new QLabel(chartTempContainer);
        chartTempPlaceholder->setObjectName("chartTempPlaceholder");
        chartTempPlaceholder->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 14px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        chartTempPlaceholder->setAlignment(Qt::AlignmentFlag::AlignCenter);

        chartTempLayout->addWidget(chartTempPlaceholder);


        chartGrid->addWidget(chartTempContainer, 0, 0, 1, 1);

        chartHumidityContainer = new QFrame(pageChart);
        chartHumidityContainer->setObjectName("chartHumidityContainer");
        sizePolicy.setHeightForWidth(chartHumidityContainer->sizePolicy().hasHeightForWidth());
        chartHumidityContainer->setSizePolicy(sizePolicy);
        chartHumidityContainer->setMinimumSize(QSize(0, 160));
        chartHumidityContainer->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"    border: 1px dashed #C7D3E6;\n"
"}"));
        chartHumidityContainer->setFrameShape(QFrame::Shape::NoFrame);
        chartHumidityLayout = new QVBoxLayout(chartHumidityContainer);
        chartHumidityLayout->setSpacing(8);
        chartHumidityLayout->setObjectName("chartHumidityLayout");
        chartHumidityLayout->setContentsMargins(20, 16, 20, 16);
        chartHumidityPlaceholder = new QLabel(chartHumidityContainer);
        chartHumidityPlaceholder->setObjectName("chartHumidityPlaceholder");
        chartHumidityPlaceholder->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 14px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        chartHumidityPlaceholder->setAlignment(Qt::AlignmentFlag::AlignCenter);

        chartHumidityLayout->addWidget(chartHumidityPlaceholder);


        chartGrid->addWidget(chartHumidityContainer, 0, 1, 1, 1);

        chartLightContainer = new QFrame(pageChart);
        chartLightContainer->setObjectName("chartLightContainer");
        sizePolicy.setHeightForWidth(chartLightContainer->sizePolicy().hasHeightForWidth());
        chartLightContainer->setSizePolicy(sizePolicy);
        chartLightContainer->setMinimumSize(QSize(0, 160));
        chartLightContainer->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"    border: 1px dashed #C7D3E6;\n"
"}"));
        chartLightContainer->setFrameShape(QFrame::Shape::NoFrame);
        chartLightLayout = new QVBoxLayout(chartLightContainer);
        chartLightLayout->setSpacing(8);
        chartLightLayout->setObjectName("chartLightLayout");
        chartLightLayout->setContentsMargins(20, 16, 20, 16);
        chartLightPlaceholder = new QLabel(chartLightContainer);
        chartLightPlaceholder->setObjectName("chartLightPlaceholder");
        chartLightPlaceholder->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 14px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        chartLightPlaceholder->setAlignment(Qt::AlignmentFlag::AlignCenter);

        chartLightLayout->addWidget(chartLightPlaceholder);


        chartGrid->addWidget(chartLightContainer, 1, 0, 1, 1);

        chartSmokeContainer = new QFrame(pageChart);
        chartSmokeContainer->setObjectName("chartSmokeContainer");
        sizePolicy.setHeightForWidth(chartSmokeContainer->sizePolicy().hasHeightForWidth());
        chartSmokeContainer->setSizePolicy(sizePolicy);
        chartSmokeContainer->setMinimumSize(QSize(0, 160));
        chartSmokeContainer->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"    border: 1px dashed #C7D3E6;\n"
"}"));
        chartSmokeContainer->setFrameShape(QFrame::Shape::NoFrame);
        chartSmokeLayout = new QVBoxLayout(chartSmokeContainer);
        chartSmokeLayout->setSpacing(8);
        chartSmokeLayout->setObjectName("chartSmokeLayout");
        chartSmokeLayout->setContentsMargins(20, 16, 20, 16);
        chartSmokePlaceholder = new QLabel(chartSmokeContainer);
        chartSmokePlaceholder->setObjectName("chartSmokePlaceholder");
        chartSmokePlaceholder->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 14px;\n"
"    color: #98A2B3;\n"
"    background: transparent;\n"
"}"));
        chartSmokePlaceholder->setAlignment(Qt::AlignmentFlag::AlignCenter);

        chartSmokeLayout->addWidget(chartSmokePlaceholder);


        chartGrid->addWidget(chartSmokeContainer, 1, 1, 1, 1);


        pageChartLayout->addLayout(chartGrid);

        stackedWidget->addWidget(pageChart);
        pageMotion = new QWidget();
        pageMotion->setObjectName("pageMotion");
        pageMotionLayout = new QVBoxLayout(pageMotion);
        pageMotionLayout->setSpacing(16);
        pageMotionLayout->setObjectName("pageMotionLayout");
        pageMotionLayout->setContentsMargins(32, 24, 32, 24);
        motionTitleLabel = new QLabel(pageMotion);
        motionTitleLabel->setObjectName("motionTitleLabel");
        motionTitleLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));

        pageMotionLayout->addWidget(motionTitleLabel);

        motionCardsLayout = new QHBoxLayout();
        motionCardsLayout->setSpacing(20);
        motionCardsLayout->setObjectName("motionCardsLayout");
        accelCard = new QFrame(pageMotion);
        accelCard->setObjectName("accelCard");
        accelCard->setMinimumSize(QSize(0, 360));
        accelCard->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"}"));
        accelCard->setFrameShape(QFrame::Shape::NoFrame);
        accelCardLayout = new QVBoxLayout(accelCard);
        accelCardLayout->setSpacing(12);
        accelCardLayout->setObjectName("accelCardLayout");
        accelCardLayout->setContentsMargins(24, 20, 24, 20);
        accelCardTitle = new QLabel(accelCard);
        accelCardTitle->setObjectName("accelCardTitle");
        QSizePolicy sizePolicy1(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Fixed);
        sizePolicy1.setHorizontalStretch(0);
        sizePolicy1.setVerticalStretch(0);
        sizePolicy1.setHeightForWidth(accelCardTitle->sizePolicy().hasHeightForWidth());
        accelCardTitle->setSizePolicy(sizePolicy1);
        accelCardTitle->setMinimumSize(QSize(0, 64));
        accelCardTitle->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));

        accelCardLayout->addWidget(accelCardTitle);

        verticalSpacer = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);

        accelCardLayout->addItem(verticalSpacer);

        accelGrid = new QGridLayout();
        accelGrid->setObjectName("accelGrid");
        accelGrid->setHorizontalSpacing(16);
        accelGrid->setVerticalSpacing(0);
        accelXNameLabel = new QLabel(accelCard);
        accelXNameLabel->setObjectName("accelXNameLabel");
        QFont font;
        accelXNameLabel->setFont(font);
        accelXNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        accelGrid->addWidget(accelXNameLabel, 0, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        accelXValueLabel = new QLabel(accelCard);
        accelXValueLabel->setObjectName("accelXValueLabel");
        accelXValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        accelXValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        accelGrid->addWidget(accelXValueLabel, 0, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        accelYNameLabel = new QLabel(accelCard);
        accelYNameLabel->setObjectName("accelYNameLabel");
        accelYNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        accelGrid->addWidget(accelYNameLabel, 1, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        accelYValueLabel = new QLabel(accelCard);
        accelYValueLabel->setObjectName("accelYValueLabel");
        accelYValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        accelYValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        accelGrid->addWidget(accelYValueLabel, 1, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        accelZNameLabel = new QLabel(accelCard);
        accelZNameLabel->setObjectName("accelZNameLabel");
        accelZNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        accelGrid->addWidget(accelZNameLabel, 2, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        accelZValueLabel = new QLabel(accelCard);
        accelZValueLabel->setObjectName("accelZValueLabel");
        accelZValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        accelZValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        accelGrid->addWidget(accelZValueLabel, 2, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);


        accelCardLayout->addLayout(accelGrid);


        motionCardsLayout->addWidget(accelCard);

        gyroCard = new QFrame(pageMotion);
        gyroCard->setObjectName("gyroCard");
        gyroCard->setMinimumSize(QSize(0, 220));
        gyroCard->setStyleSheet(QString::fromUtf8("QFrame {\n"
"    background-color: #FFFFFF;\n"
"    border-radius: 12px;\n"
"}"));
        gyroCard->setFrameShape(QFrame::Shape::NoFrame);
        gyroCardLayout = new QVBoxLayout(gyroCard);
        gyroCardLayout->setSpacing(12);
        gyroCardLayout->setObjectName("gyroCardLayout");
        gyroCardLayout->setContentsMargins(24, 20, 24, 20);
        gyroCardTitle = new QLabel(gyroCard);
        gyroCardTitle->setObjectName("gyroCardTitle");
        sizePolicy1.setHeightForWidth(gyroCardTitle->sizePolicy().hasHeightForWidth());
        gyroCardTitle->setSizePolicy(sizePolicy1);
        gyroCardTitle->setMinimumSize(QSize(0, 64));
        gyroCardTitle->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));

        gyroCardLayout->addWidget(gyroCardTitle);

        verticalSpacer_2 = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Fixed);

        gyroCardLayout->addItem(verticalSpacer_2);

        gyroGrid = new QGridLayout();
        gyroGrid->setObjectName("gyroGrid");
        gyroGrid->setHorizontalSpacing(16);
        gyroGrid->setVerticalSpacing(10);
        gyroZValueLabel = new QLabel(gyroCard);
        gyroZValueLabel->setObjectName("gyroZValueLabel");
        gyroZValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        gyroZValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        gyroGrid->addWidget(gyroZValueLabel, 2, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        gyroXNameLabel = new QLabel(gyroCard);
        gyroXNameLabel->setObjectName("gyroXNameLabel");
        gyroXNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        gyroGrid->addWidget(gyroXNameLabel, 0, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        gyroYValueLabel = new QLabel(gyroCard);
        gyroYValueLabel->setObjectName("gyroYValueLabel");
        gyroYValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        gyroYValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        gyroGrid->addWidget(gyroYValueLabel, 1, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        gyroZNameLabel = new QLabel(gyroCard);
        gyroZNameLabel->setObjectName("gyroZNameLabel");
        gyroZNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        gyroGrid->addWidget(gyroZNameLabel, 2, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        gyroXValueLabel = new QLabel(gyroCard);
        gyroXValueLabel->setObjectName("gyroXValueLabel");
        gyroXValueLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    font-weight: bold;\n"
"    color: #1E2A38;\n"
"    background: transparent;\n"
"}"));
        gyroXValueLabel->setAlignment(Qt::AlignmentFlag::AlignRight|Qt::AlignmentFlag::AlignVCenter);

        gyroGrid->addWidget(gyroXValueLabel, 0, 1, 1, 1, Qt::AlignmentFlag::AlignHCenter);

        gyroYNameLabel = new QLabel(gyroCard);
        gyroYNameLabel->setObjectName("gyroYNameLabel");
        gyroYNameLabel->setStyleSheet(QString::fromUtf8("QLabel {\n"
"    font-size: 24px;\n"
"    color: #667085;\n"
"    background: transparent;\n"
"}"));

        gyroGrid->addWidget(gyroYNameLabel, 1, 0, 1, 1, Qt::AlignmentFlag::AlignHCenter);


        gyroCardLayout->addLayout(gyroGrid);


        motionCardsLayout->addWidget(gyroCard);


        pageMotionLayout->addLayout(motionCardsLayout);

        motionBottomSpacer = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        pageMotionLayout->addItem(motionBottomSpacer);

        stackedWidget->addWidget(pageMotion);

        mainLayout->addWidget(stackedWidget);


        retranslateUi(Sensor);
        QObject::connect(navList, &QListWidget::currentRowChanged, stackedWidget, &QStackedWidget::setCurrentIndex);

        navList->setCurrentRow(-1);
        stackedWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(Sensor);
    } // setupUi

    void retranslateUi(QDialog *Sensor)
    {
        Sensor->setWindowTitle(QCoreApplication::translate("Sensor", "\344\274\240\346\204\237\345\231\250", nullptr));
        backButton->setText(QCoreApplication::translate("Sensor", "\350\277\224\345\233\236", nullptr));

        const bool __sortingEnabled = navList->isSortingEnabled();
        navList->setSortingEnabled(false);
        QListWidgetItem *___qlistwidgetitem = navList->item(0);
        ___qlistwidgetitem->setText(QCoreApplication::translate("Sensor", " \344\273\252\350\241\250\347\233\230", nullptr));
        QListWidgetItem *___qlistwidgetitem1 = navList->item(1);
        ___qlistwidgetitem1->setText(QCoreApplication::translate("Sensor", " \350\266\213\345\212\277\346\233\262\347\272\277", nullptr));
        QListWidgetItem *___qlistwidgetitem2 = navList->item(2);
        ___qlistwidgetitem2->setText(QCoreApplication::translate("Sensor", " \350\277\220\345\212\250\346\225\260\346\215\256", nullptr));
        navList->setSortingEnabled(__sortingEnabled);

        gaugeTitleLabel->setText(QCoreApplication::translate("Sensor", "\344\274\240\346\204\237\345\231\250\344\273\252\350\241\250\347\233\230", nullptr));
        humidityNameLabel->setText(QCoreApplication::translate("Sensor", "\346\271\277\345\272\246", nullptr));
        humidityValueLabel->setText(QCoreApplication::translate("Sensor", "0.0", nullptr));
        humidityUnitLabel->setText(QCoreApplication::translate("Sensor", "%", nullptr));
        lightNameLabel->setText(QCoreApplication::translate("Sensor", "\345\205\211\347\205\247", nullptr));
        lightValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        lightUnitLabel->setText(QCoreApplication::translate("Sensor", "lux", nullptr));
        tempNameLabel->setText(QCoreApplication::translate("Sensor", "\346\270\251\345\272\246", nullptr));
        tempValueLabel->setText(QCoreApplication::translate("Sensor", "0.0", nullptr));
        tempUnitLabel->setText(QCoreApplication::translate("Sensor", "\302\260C", nullptr));
        smokeNameLabel->setText(QCoreApplication::translate("Sensor", "\347\203\237\351\233\276\346\265\223\345\272\246", nullptr));
        smokeValueLabel->setText(QCoreApplication::translate("Sensor", "0", nullptr));
        smokeUnitLabel->setText(QCoreApplication::translate("Sensor", "%", nullptr));
        chartTitleLabel->setText(QCoreApplication::translate("Sensor", "\350\266\213\345\212\277\346\233\262\347\272\277", nullptr));
        chartTempPlaceholder->setText(QCoreApplication::translate("Sensor", "\346\212\230\347\272\277\345\233\276\345\215\240\344\275\215\345\214\272\345\237\237", nullptr));
        chartHumidityPlaceholder->setText(QCoreApplication::translate("Sensor", "\346\212\230\347\272\277\345\233\276\345\215\240\344\275\215\345\214\272\345\237\237", nullptr));
        chartLightPlaceholder->setText(QCoreApplication::translate("Sensor", "\346\212\230\347\272\277\345\233\276\345\215\240\344\275\215\345\214\272\345\237\237", nullptr));
        chartSmokePlaceholder->setText(QCoreApplication::translate("Sensor", "\346\212\230\347\272\277\345\233\276\345\215\240\344\275\215\345\214\272\345\237\237", nullptr));
        motionTitleLabel->setText(QCoreApplication::translate("Sensor", "\350\277\220\345\212\250\346\225\260\346\215\256", nullptr));
        accelCardTitle->setText(QCoreApplication::translate("Sensor", "\345\212\240\351\200\237\345\272\246 (m/s\302\262)", nullptr));
        accelXNameLabel->setText(QCoreApplication::translate("Sensor", "X \350\275\264", nullptr));
        accelXValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        accelYNameLabel->setText(QCoreApplication::translate("Sensor", "Y \350\275\264", nullptr));
        accelYValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        accelZNameLabel->setText(QCoreApplication::translate("Sensor", "Z \350\275\264", nullptr));
        accelZValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        gyroCardTitle->setText(QCoreApplication::translate("Sensor", "\350\247\222\351\200\237\345\272\246 (rad/s)", nullptr));
        gyroZValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        gyroXNameLabel->setText(QCoreApplication::translate("Sensor", "X \350\275\264", nullptr));
        gyroYValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        gyroZNameLabel->setText(QCoreApplication::translate("Sensor", "Z \350\275\264", nullptr));
        gyroXValueLabel->setText(QCoreApplication::translate("Sensor", "0.00", nullptr));
        gyroYNameLabel->setText(QCoreApplication::translate("Sensor", "Y \350\275\264", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Sensor: public Ui_Sensor {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_SENSOR_H
