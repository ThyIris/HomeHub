#ifndef SETTINGS_H
#define SETTINGS_H

#include <QDialog>
#include <QString>
#include <QList>
#include <QPointer>

class QListWidget;
class QListWidgetItem;
class QQuickWidget;
class QComboBox;
class QLineEdit;

namespace Ui {
class Settings;
}

class Settings : public QDialog
{
    Q_OBJECT

public:
    struct WifiEntry {
        QString bssid;
        int freq = 0;
        int signalDbm = -100;
        QString flags;
        QString ssid;
        bool needPassword = false;
        int signalLevel = 1; // 3: 强, 2: 中, 1: 弱
    };

    explicit Settings(QWidget *parent = nullptr);
    ~Settings();

    // 查询当前已连接的 Wi-Fi 网络并刷新界面标签
    // 已连接：返回 true，输出 ssid 与信号强度等级（1~3）；未连接：返回 false，输出空字符串与 0
    bool refreshConnectedWifi(QString &ssid, int &signalLevel);

private slots:
    void onAutoBrightnessCheckCheckStateChanged(const Qt::CheckState &arg1);

private:
    void startWifiScanResults();
    QList<WifiEntry> parseScanResults(const QString &output) const;
    int calcSignalLevel(int signalDbm) const;
    bool isEncrypted(const QString &flags) const;
    void populateWifiList(const QList<WifiEntry> &entries);
    void addWifiRowWidget(QListWidget *listWidget, const WifiEntry &entry);

    void openWifiConfigPopup(const WifiEntry &entry);
    bool saveWifiConfigToFile(const QString &ssid,
                              const QString &psk,
                              int priority,
                              bool needPassword,
                              QString *errMsg = nullptr) const;

private:
    Ui::Settings *ui;
};

#endif // SETTINGS_H