#ifndef WIFICONFIGDIALOG_H
#define WIFICONFIGDIALOG_H

#include <QDialog>
#include <QPointer>
#include <QString>

class QQuickWidget;
class QTimer;

namespace Ui {
class WifiConfigDialog;
}

class WifiConfigDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WifiConfigDialog(const QString &ssid,
                              bool needPassword,
                              QWidget *parent = nullptr);
    ~WifiConfigDialog() override;

    QString password() const;
    int selectedPriority() const;

    // 写入文件成功后调用：重载 wpa 并等待连接成功或 30s 超时
    void startWaitingForConnection();
    // 停止连接轮询与计数，恢复控件状态
    void stopWaitingForConnection(const QString &statusText = QString());

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void setupVirtualKeyboard();
    void updateVirtualKeyboardVisibility();
    void cleanupKeyboard();
    void triggerWpaReconfigure();
    void pollWpaStatus();
    void setWaitingUi(bool waiting);

    Ui::WifiConfigDialog *ui;
    QString m_ssid;
    bool m_needPassword = false;
    int m_originWidth = 1024;
    int m_originHeight = 310;
    QPointer<QQuickWidget> m_keyboardWidget;
    bool m_kbExpanded = false;   // 弹窗是否为键盘临时拉高过

    QTimer *m_pollTimer = nullptr;
    int m_elapsedSec = 0;
    bool m_waitingConnect = false;
};

#endif // WIFICONFIGDIALOG_H