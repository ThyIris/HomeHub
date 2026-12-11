#include "settings.h"
#include "ui_settings.h"
#include "wificonfigdialog.h"

#include <QProcess>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidgetItem>
#include <QPixmap>
#include <QIcon>
#include <QStyle>
#include <QDebug>
#include <QRegularExpression>
#include <QGuiApplication>
#include <QInputMethod>
#include <QScroller>
#include <QFile>
#include <QSaveFile>
#include <algorithm>

#include "../../common/jsonrpc.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"

namespace {

static const char *kWpaConfPath = "/etc/wpa_supplicant.conf";

QIcon signalIconForLevel(int level, QWidget *widget)
{
    QString resPath;
    switch (level) {
    case 3:
        resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_strong_black.png");
        break;
    case 2:
        resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_medium_black.png");
        break;
    case 1:
    default:
        resPath = QStringLiteral(":/pics/Icons/pics/Icons/wifi_singal_weak_black.png");
        break;
    }

    QIcon icon(resPath);
    if (!icon.isNull()) {
        return icon;
    }
    return widget->style()->standardIcon(
        level >= 2 ? QStyle::SP_DriveNetIcon : QStyle::SP_MessageBoxWarning);
}

QIcon lockIcon(QWidget *widget)
{
    QIcon icon(QStringLiteral(":/pics/Icons/pics/Icons/wifi_lock_icon.png"));
    if (!icon.isNull()) {
        return icon;
    }
    return widget->style()->standardIcon(QStyle::SP_MessageBoxInformation);
}

QString escapeWpaString(const QString &raw)
{
    QString s = raw;
    s.replace('\\', QStringLiteral("\\\\"));
    s.replace('"', QStringLiteral("\\\""));
    return s;
}

QString unescapeWpaQuoted(const QString &quoted)
{
    QString t = quoted.trimmed();
    if (t.size() >= 2 && t.startsWith('"') && t.endsWith('"')) {
        t = t.mid(1, t.size() - 2);
    }
    t.replace(QStringLiteral("\\\""), QStringLiteral("\""));
    t.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
    return t;
}

QString buildNetworkBlock(const QString &ssid,
                          const QString &psk,
                          int priority,
                          bool needPassword)
{
    QString block;
    block += QStringLiteral("network={\n");
    block += QStringLiteral("  ssid=\"%1\"\n").arg(escapeWpaString(ssid));
    if (needPassword && !psk.isEmpty()) {
        block += QStringLiteral("  psk=\"%1\"\n").arg(escapeWpaString(psk));
    } else {
        block += QStringLiteral("  key_mgmt=NONE\n");
    }
    block += QStringLiteral("  priority=%1\n").arg(priority);
    block += QStringLiteral("}\n");
    return block;
}

} // namespace

Settings::Settings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Settings)
{
    ui->setupUi(this);
    connect(ui->autoBrightnessCheck, &QCheckBox::checkStateChanged, this, &Settings::onAutoBrightnessCheckCheckStateChanged);

    QScroller::grabGesture(ui->wifiList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->wifiList->viewport(), QScroller::LeftMouseButtonGesture);

    ui->navList->setIconSize(QSize(22, 22));
    ui->navList->item(0)->setIcon(QIcon(":/pics/Icons/pics/Icons/wifi_2.png"));
    ui->navList->item(1)->setIcon(QIcon(":/pics/Icons/pics/Icons/videoplayer_volume_icon.png"));
    ui->navList->item(2)->setIcon(QIcon(":/pics/Icons/pics/Icons/als.png"));

    connect(ui->headphoneSlider, &QSlider::valueChanged, this, [this](int val){
        this->ui->headphoneValue->setText(QString::number(val)+"%");
    });
    connect(ui->speakerSlider, &QSlider::valueChanged, this, [this](int val){
        this->ui->speakerValue->setText(QString::number(val)+"%");
    });
    connect(ui->brightnessSlider, &QSlider::valueChanged, this, [this](int val){
        this->ui->brightnessValue->setText(QString::number(val)+"%");
    });

    // 耳机音量拖动松手
    connect(ui->headphoneSlider, &QSlider::sliderReleased, this, [this]() {
        const int val = ui->headphoneSlider->value();
        int ret;
        extern int guid_socket_fd;
        extern sqlite3 *db;
        ret = CJson_SocketSend(HEADPHONE_VOICE_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, val, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    });

    // 扬声器音量拖动松手
    connect(ui->speakerSlider, &QSlider::sliderReleased, this, [this]() {
        const int val = ui->speakerSlider->value();
        int ret;
        extern int guid_socket_fd;
        extern sqlite3 *db;
        ret = CJson_SocketSend(SPEAKER_VOICE_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, val, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    });

    // 屏幕亮度拖动松手
    connect(ui->brightnessSlider, &QSlider::sliderReleased, this, [this]() {
        int ret;
        extern int guid_socket_fd;
        extern sqlite3 *db;
        ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, ui->brightnessSlider->value(), false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    });


    connect(ui->autoBrightnessCheck, &QCheckBox::checkStateChanged, this, [this](const Qt::CheckState &state){
        if(state)
            this->ui->brightnessSlider->setEnabled(false);
        else
            this->ui->brightnessSlider->setEnabled(true);
    });
    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        if (QGuiApplication::inputMethod()) {
            QGuiApplication::inputMethod()->hide();
        }
        if (parent) parent->show();
        this->hide();
    });

    connect(ui->scanButton, &QPushButton::clicked, this, [this](){
        startWifiScanResults();
    });

    connect(ui->wifiList, &QListWidget::itemClicked, this, [this](QListWidgetItem *item){
        if (!item) return;
        WifiEntry entry;
        entry.ssid         = item->data(Qt::UserRole).toString();
        entry.needPassword = item->data(Qt::UserRole + 1).toBool();
        entry.bssid        = item->data(Qt::UserRole + 2).toString();
        entry.flags        = item->data(Qt::UserRole + 3).toString();
        if (entry.ssid.isEmpty() || entry.ssid == QStringLiteral("[隐藏网络]")) {
            return;
        }
        openWifiConfigPopup(entry);
    });
}

Settings::~Settings()
{
    delete ui;
}

void Settings::openWifiConfigPopup(const WifiEntry &entry)
{
    WifiConfigDialog dialog(entry.ssid, entry.needPassword, this);

    connect(&dialog, &QDialog::accepted, this, [&dialog, &entry, this]() {
        QString errMsg;
        const int prio = dialog.selectedPriority();
        const QString pwd = dialog.password();
        if (!saveWifiConfigToFile(entry.ssid, pwd, prio, entry.needPassword, &errMsg)) {
            qWarning() << "写入 wpa_supplicant.conf 失败:" << errMsg;
            dialog.reject();
            return;
        }
        dialog.startWaitingForConnection();
    });

    if (dialog.exec() == QDialog::Accepted) {
        // 连接成功：左侧显示 ssid，右侧标签置空
        ui->currentWifiName->setText(entry.ssid);
        ui->currentStatusText->setText(QStringLiteral("已连接"));
        startWifiScanResults();
    }
}

bool Settings::saveWifiConfigToFile(const QString &ssid,
                                    const QString &psk,
                                    int priority,
                                    bool needPassword,
                                    QString *errMsg) const
{
    QString content;
    QFile readFile(QString::fromLatin1(kWpaConfPath));
    if (readFile.exists()) {
        if (!readFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            if (errMsg) *errMsg = readFile.errorString();
            return false;
        }
        content = QString::fromUtf8(readFile.readAll());
        readFile.close();
    }

    if (content.trimmed().isEmpty()) {
        content = QStringLiteral("ctrl_interface=/var/run/wpa_supplicant\nap_scan=1\n\n");
    }

    static const QRegularExpression netStartRe(QStringLiteral(R"(network\s*=\s*\{)"));
    static const QRegularExpression ssidLineRe(
        QStringLiteral(R"((?:^|\n)([ \t]*)ssid\s*=\s*("(?:\\.|[^"\\])*"))"));

    bool matchedExisting = false;
    int searchPos = 0;

    while (searchPos < content.length()) {
        const QRegularExpressionMatch m = netStartRe.match(content, searchPos);
        if (!m.hasMatch()) {
            break;
        }

        int braceDepth = 0;
        int i = m.capturedEnd() - 1;
        bool foundEnd = false;
        for (; i < content.length(); ++i) {
            if (content.at(i) == '{') {
                ++braceDepth;
            } else if (content.at(i) == '}') {
                --braceDepth;
                if (braceDepth == 0) {
                    foundEnd = true;
                    break;
                }
            }
        }

        if (!foundEnd) {
            break;
        }

        const int blockStart = m.capturedStart();
        const int blockEnd = i + 1;
        QString blockStr = content.mid(blockStart, blockEnd - blockStart);

        const QRegularExpressionMatch ssidMatch = ssidLineRe.match(blockStr);
        const QString existingSsid = ssidMatch.hasMatch()
                                         ? unescapeWpaQuoted(ssidMatch.captured(2))
                                         : QString();

        if (existingSsid == ssid) {
            matchedExisting = true;
            const QString indent = ssidMatch.hasMatch() ? ssidMatch.captured(1) : QStringLiteral("  ");

            QRegularExpression pskLineRe(
                QStringLiteral(R"((?m)^[ \t]*psk\s*=.*$)"));
            QRegularExpression keyMgmtLineRe(
                QStringLiteral(R"((?m)^[ \t]*key_mgmt\s*=.*$)"));

            if (needPassword && !psk.isEmpty()) {
                const QString newPskLine = QStringLiteral("%1psk=\"%2\"")
                .arg(indent, escapeWpaString(psk));
                if (blockStr.contains(pskLineRe)) {
                    blockStr.replace(pskLineRe, newPskLine);
                } else if (blockStr.contains(keyMgmtLineRe)) {
                    blockStr.replace(keyMgmtLineRe, newPskLine);
                } else {
                    const int closeIdx = blockStr.lastIndexOf('}');
                    if (closeIdx != -1) {
                        blockStr.insert(closeIdx, newPskLine + QStringLiteral("\n"));
                    }
                }
            } else if (!needPassword) {
                const QString newOpenLine = QStringLiteral("%1key_mgmt=NONE").arg(indent);
                if (blockStr.contains(pskLineRe)) {
                    blockStr.replace(pskLineRe, newOpenLine);
                } else if (blockStr.contains(keyMgmtLineRe)) {
                    blockStr.replace(keyMgmtLineRe, newOpenLine);
                } else {
                    const int closeIdx = blockStr.lastIndexOf('}');
                    if (closeIdx != -1) {
                        blockStr.insert(closeIdx, newOpenLine + QStringLiteral("\n"));
                    }
                }
            }

            QRegularExpression prioLineRe(
                QStringLiteral(R"((?m)^[ \t]*priority\s*=.*$)"));
            const QString newPrioLine = QStringLiteral("%1priority=%2")
                                            .arg(indent)
                                            .arg(priority);
            if (blockStr.contains(prioLineRe)) {
                blockStr.replace(prioLineRe, newPrioLine);
            } else {
                const int closeIdx = blockStr.lastIndexOf('}');
                if (closeIdx != -1) {
                    blockStr.insert(closeIdx, newPrioLine + QStringLiteral("\n"));
                }
            }

            content.replace(blockStart, blockEnd - blockStart, blockStr);
            searchPos = blockStart + blockStr.length();
        } else {
            searchPos = blockEnd;
        }
    }

    if (!matchedExisting) {
        if (!content.endsWith('\n')) {
            content.append('\n');
        }
        if (!content.endsWith(QStringLiteral("\n\n"))) {
            content.append('\n');
        }
        content.append(buildNetworkBlock(ssid, psk, priority, needPassword));
    }

    QSaveFile saveFile(QString::fromLatin1(kWpaConfPath));
    if (!saveFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (errMsg) *errMsg = saveFile.errorString();
        return false;
    }
    const QByteArray bytes = content.toUtf8();
    if (saveFile.write(bytes) != bytes.size() || !saveFile.commit()) {
        if (errMsg) *errMsg = saveFile.errorString();
        return false;
    }
    return true;
}

int Settings::calcSignalLevel(int signalDbm) const
{
    if (signalDbm >= -60) {
        return 3;
    }
    if (signalDbm >= -75) {
        return 2;
    }
    return 1;
}

bool Settings::isEncrypted(const QString &flags) const
{
    const QString upper = flags.toUpper();
    return upper.contains(QStringLiteral("WPA"))
           || upper.contains(QStringLiteral("WEP"))
           || upper.contains(QStringLiteral("SAE"))
           || upper.contains(QStringLiteral("OWE"))
           || upper.contains(QStringLiteral("EAP"));
}

QList<Settings::WifiEntry> Settings::parseScanResults(const QString &output) const
{
    QList<WifiEntry> result;
    const QStringList lines = output.split('\n', Qt::SkipEmptyParts);

    static const QRegularExpression lineRe(
        QStringLiteral(R"(^\s*(\S+)\s+(\S+)\s+(-?\d+)\s+(\[[^\]]*\](?:\[[^\]]*\])*)\s*(.*)$)"));

    for (const QString &rawLine : lines) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QStringLiteral("bssid"), Qt::CaseInsensitive)) {
            continue;
        }

        const QRegularExpressionMatch match = lineRe.match(line);
        if (!match.hasMatch()) {
            continue;
        }

        WifiEntry entry;
        entry.bssid = match.captured(1).trimmed();
        entry.freq = match.captured(2).trimmed().toInt();
        entry.signalDbm = match.captured(3).trimmed().toInt();
        entry.flags = match.captured(4).trimmed();
        entry.ssid = match.captured(5).trimmed();

        entry.needPassword = isEncrypted(entry.flags);
        entry.signalLevel = calcSignalLevel(entry.signalDbm);

        if (entry.ssid.isEmpty()) {
            entry.ssid = QStringLiteral("[隐藏网络]");
        }

        result.append(entry);
    }

    QList<WifiEntry> deduped;
    for (const WifiEntry &item : result) {
        int foundIdx = -1;
        for (int i = 0; i < deduped.size(); ++i) {
            if (deduped.at(i).ssid == item.ssid) {
                foundIdx = i;
                break;
            }
        }
        if (foundIdx < 0) {
            deduped.append(item);
        } else if (item.signalDbm > deduped.at(foundIdx).signalDbm) {
            deduped[foundIdx] = item;
        }
    }

    std::sort(deduped.begin(), deduped.end(), [](const WifiEntry &a, const WifiEntry &b) {
        return a.signalDbm > b.signalDbm;
    });

    return deduped;
}

void Settings::addWifiRowWidget(QListWidget *listWidget, const WifiEntry &entry)
{
    auto *item = new QListWidgetItem(listWidget);
    item->setSizeHint(QSize(0, 48));
    item->setData(Qt::UserRole, entry.ssid);
    item->setData(Qt::UserRole + 1, entry.needPassword);
    item->setData(Qt::UserRole + 2, entry.bssid);
    item->setData(Qt::UserRole + 3, entry.flags);

    auto *rowWidget = new QWidget(listWidget);
    rowWidget->setAttribute(Qt::WA_TranslucentBackground);

    auto *layout = new QHBoxLayout(rowWidget);
    layout->setContentsMargins(20, 4, 20, 4);
    layout->setSpacing(12);

    auto *nameLabel = new QLabel(entry.ssid, rowWidget);
    nameLabel->setStyleSheet(QStringLiteral(
        "color: #1E2A38; font-size: 16px; background: transparent;"));
    layout->addWidget(nameLabel);

    layout->addStretch();

    if (entry.needPassword) {
        auto *lockLabel = new QLabel(rowWidget);
        lockLabel->setPixmap(lockIcon(rowWidget).pixmap(20, 20));
        lockLabel->setFixedSize(22, 22);
        lockLabel->setAlignment(Qt::AlignCenter);
        lockLabel->setStyleSheet(QStringLiteral("background: transparent;"));
        layout->addWidget(lockLabel);
    }

    auto *signalLabel = new QLabel(rowWidget);
    signalLabel->setPixmap(signalIconForLevel(entry.signalLevel, rowWidget).pixmap(22, 22));
    signalLabel->setFixedSize(24, 24);
    signalLabel->setAlignment(Qt::AlignCenter);
    signalLabel->setStyleSheet(QStringLiteral("background: transparent;"));
    layout->addWidget(signalLabel);

    listWidget->setItemWidget(item, rowWidget);
}

void Settings::populateWifiList(const QList<WifiEntry> &entries)
{
    ui->wifiList->clear();
    for (const WifiEntry &entry : entries) {
        addWifiRowWidget(ui->wifiList, entry);
    }
}

void Settings::startWifiScanResults()
{
    ui->scanButton->setEnabled(false);
    ui->scanButton->setText(QStringLiteral("扫描中..."));

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, proc](int exitCode, QProcess::ExitStatus status) {
                const QString stdoutText = QString::fromUtf8(proc->readAllStandardOutput());
                const QString stderrText = QString::fromUtf8(proc->readAllStandardError());
                proc->deleteLater();

                ui->scanButton->setEnabled(true);
                ui->scanButton->setText(QStringLiteral("扫描"));

                if (status != QProcess::NormalExit || exitCode != 0) {
                    qWarning() << "wpa_cli scan_results failed:" << exitCode << stderrText;
                    return;
                }

                const QList<WifiEntry> entries = parseScanResults(stdoutText);
                populateWifiList(entries);
            });

    proc->start(QStringLiteral("wpa_cli"),
                {QStringLiteral("-i"), QStringLiteral("wlan0"), QStringLiteral("scan_results")});
}

bool Settings::refreshConnectedWifi(QString &ssid, int &signalLevel)
{
    ssid.clear();
    signalLevel = 0;

    QProcess statusProc;
    statusProc.start(QStringLiteral("wpa_cli"),
                     {QStringLiteral("-i"), QStringLiteral("wlan0"), QStringLiteral("status")});
    statusProc.waitForFinished(2000);

    const QString statusOut = QString::fromUtf8(statusProc.readAllStandardOutput());
    QString wpaState;
    QString connectedSsid;

    const QStringList lines = statusOut.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("wpa_state="))) {
            wpaState = t.mid(QStringLiteral("wpa_state=").size()).trimmed();
        } else if (t.startsWith(QStringLiteral("ssid="))) {
            connectedSsid = t.mid(QStringLiteral("ssid=").size()).trimmed();
            if (connectedSsid.size() >= 2
                && connectedSsid.startsWith('"')
                && connectedSsid.endsWith('"')) {
                connectedSsid = connectedSsid.mid(1, connectedSsid.size() - 2);
            }
        }
    }

    if (wpaState != QStringLiteral("COMPLETED") || connectedSsid.isEmpty()) {
        if (ui && ui->currentWifiName) {
            ui->currentWifiName->setText(QStringLiteral("未连接"));
        }
        if (ui && ui->currentStatusText) {
            ui->currentStatusText->setText(QStringLiteral("未连接"));
        }
        return false;
    }

    // 查询当前信号 RSSI（dBm），若不支持 signal_poll 则回退到最近扫描结果
    int rssiDbm = 0;
    bool gotRssi = false;

    QProcess pollProc;
    pollProc.start(QStringLiteral("wpa_cli"),
                   {QStringLiteral("-i"), QStringLiteral("wlan0"), QStringLiteral("signal_poll")});
    pollProc.waitForFinished(2000);

    const QString pollOut = QString::fromUtf8(pollProc.readAllStandardOutput());
    const QStringList pollLines = pollOut.split('\n', Qt::SkipEmptyParts);
    for (const QString &line : pollLines) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("RSSI="))) {
            bool ok = false;
            const int val = t.mid(QStringLiteral("RSSI=").size()).trimmed().toInt(&ok);
            if (ok && val < 0) {
                rssiDbm = val;
                gotRssi = true;
                break;
            }
        }
    }

    if (!gotRssi && ui && ui->wifiList) {
        for (int i = 0; i < ui->wifiList->count(); ++i) {
            QListWidgetItem *item = ui->wifiList->item(i);
            if (item && item->data(Qt::UserRole).toString() == connectedSsid) {
                // 若列表里存了 signalDbm 可在此取用；无则给默认等级 2
                signalLevel = 2;
                gotRssi = true;
                break;
            }
        }
    }

    if (gotRssi && signalLevel == 0) {
        signalLevel = calcSignalLevel(rssiDbm);
    } else if (!gotRssi) {
        signalLevel = 2;
    }

    ssid = connectedSsid;
    if (ui && ui->currentWifiName) {
        ui->currentWifiName->setText(ssid);
    }
    if (ui && ui->currentStatusText) {
        ui->currentStatusText->setText(QStringLiteral("已连接"));
    }
    return true;
}
void Settings::onAutoBrightnessCheckCheckStateChanged(const Qt::CheckState &arg1)
{
    int ret;
    extern int guid_socket_fd;
    extern sqlite3 *db;
    if(arg1){
        ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_AUTO, 1, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    }
    else{
        ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_AUTO, 0, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }

        ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, ui->brightnessSlider->value(), false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
        if(ret < 0){
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", true, db);
            HubLog(HUB_LOG_ERROR, "Failed to send to hubcore", false, db);
        }
    }
}

