#include "ctrl.h"
#include "ui_ctrl.h"

#include "../../common/jsonrpc.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"

Ctrl::Ctrl(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Ctrl)
{
    ui->setupUi(this);
    connect(ui->comboBuzzerCount, &QComboBox::currentIndexChanged, this, &Ctrl::onComboBuzzerCountCurrentIndexChanged);
    connect(ui->comboBuzzerInterval, &QComboBox::currentIndexChanged, this, &Ctrl::onComboBuzzerIntervalCurrentIndexChanged);
    connect(ui->smokeSlider, &QSlider::sliderReleased, this, &Ctrl::onSmokeSliderSliderReleased);
    connect(ui->voiceSwitch, &QCheckBox::checkStateChanged, this, &Ctrl::onVoiceSwitchCheckStateChanged);
    connect(ui->lightSwitch, &QCheckBox::checkStateChanged, this, &Ctrl::onLightSwitchCheckStateChanged);

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        parent->show();
        this->hide();
    });

    connect(ui->smokeSlider, &QSlider::valueChanged, this, [this](int val){
        this->ui->smokeValueLabel->setText(QString::number(val)+"%");
    });

    connect(ui->lightSwitch, &QCheckBox::checkStateChanged, this, [this](const Qt::CheckState &state){
        if(state)
            this->ui->lightStateLabel->setText("已开启");
        else
            this->ui->lightStateLabel->setText("已关闭");
    });

    connect(ui->voiceSwitch, &QCheckBox::checkStateChanged, this, [this](const Qt::CheckState &state){
        if(state)
            this->ui->voiceStateLabel->setText("已开启");
        else
            this->ui->voiceStateLabel->setText("已关闭");
    });
}

Ctrl::~Ctrl()
{
    delete ui;
}

void Ctrl::onLightSwitchCheckStateChanged(const Qt::CheckState &arg1)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;
    if(arg1)
        ret = CJson_SocketSend(CTRLD_LIGHTSTRIP_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, '1', false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    else
        ret = CJson_SocketSend(CTRLD_LIGHTSTRIP_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, '0', false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);

    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}


void Ctrl::onVoiceSwitchCheckStateChanged(const Qt::CheckState &arg1)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;
    if(arg1)
        ret = CJson_SocketSend(CTRLD_ASPPRO_OBJECT_NAME, CTRLD_ACTION_SEND_COMMAND, ASPPRO_CMD_VOICE_DETECT_ENABLE | 1, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    else
        ret = CJson_SocketSend(CTRLD_ASPPRO_OBJECT_NAME, CTRLD_ACTION_SEND_COMMAND, ASPPRO_CMD_VOICE_DETECT_ENABLE | 0, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);

    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}


void Ctrl::onSmokeSliderSliderReleased()
{
    const int val = ui->smokeSlider->value();
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;
    ret = CJson_SocketSend(CTRLD_MQ2_OBJECT_NAME, CTRLD_ACTION_SET_THRESHOLD, val, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}


void Ctrl::onComboBuzzerIntervalCurrentIndexChanged(int index)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;

    if (index < 0) return;

    bool ok = false;

    int intervalMs = ui->comboBuzzerInterval->itemText(index).toInt(&ok);
    if (!ok) return;

    ret = CJson_SocketSend(CTRLD_BEEP_OBJECT_NAME, CTRLD_ACTION_SET_INTERVAL_MS, intervalMs, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Ctrl::onComboBuzzerCountCurrentIndexChanged(int index)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;

    if (index < 0) return;

    bool ok = false;
    int count = ui->comboBuzzerCount->itemText(index).toInt(&ok);
    if (!ok) return;

    ret = CJson_SocketSend(CTRLD_BEEP_OBJECT_NAME, CTRLD_ACTION_SET_TIMES, count, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
    }
}

void Ctrl::onLightStripOn(bool on){
    if(on)
        ui->lightSwitch->setCheckState(Qt::Checked);
    else
        ui->lightSwitch->setCheckState(Qt::Unchecked);
}