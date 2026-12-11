#include "wificonfigdialog.h"
#include "ui_wificonfigdialog.h"

#include <QTimer>
#include <QProcess>
#include <QQuickWidget>
#include <QGuiApplication>
#include <QInputMethod>
#include <QAbstractItemView>
#include <QScroller>
#include <QKeyEvent>

#include "../keyboard_helper.h"

namespace {

static const int kPopupWidth = 1024;
static const int kPopupHeight = 310;
static const int kConnectTimeoutSec = 30;
static const int kPollIntervalMs = 1000;

static void configureComboScroller(QComboBox *combo)
{
    if (!combo || !combo->view()) {
        return;
    }

    QAbstractItemView *view = combo->view();
    QWidget *vp = view->viewport();

    view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    QScroller::grabGesture(vp, QScroller::TouchGesture);
    QScroller::grabGesture(vp, QScroller::LeftMouseButtonGesture);

    QScroller *scroller = QScroller::scroller(vp);
    QScrollerProperties props = scroller->scrollerProperties();

    props.setScrollMetric(QScrollerProperties::DragStartDistance, 0.002);
    props.setScrollMetric(QScrollerProperties::MaximumVelocity, 0.6);
    props.setScrollMetric(QScrollerProperties::DecelerationFactor, 0.4);

    scroller->setScrollerProperties(props);
}

} // namespace

WifiConfigDialog::WifiConfigDialog(const QString &ssid,
                                   bool needPassword,
                                   QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::WifiConfigDialog)
    , m_ssid(ssid)
    , m_needPassword(needPassword)
{
    ui->setupUi(this);

    configureComboScroller(ui->priorityCombo);

    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setFixedWidth(kPopupWidth);
    resize(kPopupWidth, kPopupHeight);
    move(0, 0);

    m_originWidth = width();
    m_originHeight = height();

    ui->titleLabel->setText(QStringLiteral("Wi-Fi 配置：%1").arg(m_ssid));
    ui->statusLabel->clear();

    const QList<int> prioChoices = {10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
    for (int p : prioChoices) {
        ui->priorityCombo->addItem(QStringLiteral("优先级 %1").arg(p), p);
    }
    ui->priorityCombo->setCurrentIndex(0);

    if (m_needPassword) {
        ui->pwdLabel->setText(QStringLiteral("Wi-Fi 密码"));
        ui->passwordEdit->setPlaceholderText(QStringLiteral("请输入密码…"));
        ui->passwordEdit->setEchoMode(QLineEdit::Password);
        ui->passwordEdit->setEnabled(true);
    } else {
        ui->pwdLabel->setText(QStringLiteral("开放网络（无需密码）"));
        ui->passwordEdit->setPlaceholderText(QStringLiteral("该网络为公共/开放网络，可直接连接"));
        ui->passwordEdit->setEnabled(false);
    }

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &WifiConfigDialog::pollWpaStatus);

    // 连接中点击“取消”：立即停止轮询与计数并退出弹窗
    connect(ui->cancelBtn, &QPushButton::clicked, this, [this]() {
        stopWaitingForConnection();
        cleanupKeyboard();
        reject();
    });

    // 交由 Settings 写文件后调用 startWaitingForConnection()
    ui->passwordEdit->installEventFilter(this);
    connect(ui->okBtn, &QPushButton::clicked, this, [this]() {
        if (m_waitingConnect) {
            return;
        }
        cleanupKeyboard();
        emit accepted();
    });

    setupVirtualKeyboard();

    if (m_needPassword) {
        // 【旧代码】这里只做了两件事：
        //     ui->passwordEdit->setFocus();
        //     QGuiApplication::inputMethod()->show();
        //【后果】setFocus + im->show 是两步独立操作，中间焦点状态
        //         可能被弹窗自身的布局/激活过程改变，弹窗类型页面
        //         焦点又被释放，键盘开成了“没目标”的状态
        //         （no focus to send key click）。
        //【现在】showFor 把“落焦点→弹键盘”绑定成一个原子操作，
        //         任一步不成立就不弹。
        QTimer::singleShot(50, this, [this]() {
            if (!ui || !ui->passwordEdit || m_waitingConnect) return;
            if (!isVisible()) return;
            HubKeyboard::instance()->showFor(this, ui->passwordEdit);
            updateVirtualKeyboardVisibility();
        });
    }
}

WifiConfigDialog::~WifiConfigDialog()
{
    stopWaitingForConnection();
    cleanupKeyboard();
    delete ui;
}

QString WifiConfigDialog::password() const
{
    return ui && ui->passwordEdit ? ui->passwordEdit->text() : QString();
}

int WifiConfigDialog::selectedPriority() const
{
    if (!ui || !ui->priorityCombo) return 10;
    return ui->priorityCombo->currentData().toInt();
}

void WifiConfigDialog::setWaitingUi(bool waiting)
{
    m_waitingConnect = waiting;
    if (!ui) return;
    ui->okBtn->setEnabled(!waiting);
    ui->cancelBtn->setEnabled(true); // 连接中保持取消按钮可用
    ui->priorityCombo->setEnabled(!waiting);
    if (ui->passwordEdit) {
        ui->passwordEdit->setEnabled(!waiting && m_needPassword);
    }
}

void WifiConfigDialog::startWaitingForConnection()
{
    if (m_pollTimer) {
        m_pollTimer->stop();
    }
    m_elapsedSec = 0;
    setWaitingUi(true);
    ui->statusLabel->setText(
        QStringLiteral("正在更新配置并连接 %1（0/%2s）...").arg(m_ssid).arg(kConnectTimeoutSec));

    triggerWpaReconfigure();
    if (m_pollTimer) {
        m_pollTimer->start();
    }
}

void WifiConfigDialog::stopWaitingForConnection(const QString &statusText)
{
    if (m_pollTimer) {
        m_pollTimer->stop();
    }
    m_elapsedSec = 0;
    setWaitingUi(false);
    if (ui && ui->statusLabel) {
        ui->statusLabel->setText(statusText);
    }
}

void WifiConfigDialog::triggerWpaReconfigure()
{
    QProcess proc;
    proc.start(QStringLiteral("wpa_cli"),
               {QStringLiteral("-i"), QStringLiteral("wlan0"), QStringLiteral("reconfigure")});
    proc.waitForFinished(3000);
}

void WifiConfigDialog::pollWpaStatus()
{
    ++m_elapsedSec;

    QProcess proc;
    proc.start(QStringLiteral("wpa_cli"),
               {QStringLiteral("-i"), QStringLiteral("wlan0"), QStringLiteral("status")});
    proc.waitForFinished(2000);

    const QString out = QString::fromUtf8(proc.readAllStandardOutput());
    QString wpaState;
    QString connectedSsid;

    const QStringList lines = out.split('\n', Qt::SkipEmptyParts);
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

    if (wpaState == QStringLiteral("COMPLETED") && connectedSsid == m_ssid) {
        stopWaitingForConnection(QStringLiteral("已连接至 %1").arg(m_ssid));
        cleanupKeyboard();
        QDialog::accept();
        return;
    }

    if (m_elapsedSec >= kConnectTimeoutSec) {
        stopWaitingForConnection(
            QStringLiteral("连接超时（%1s），请检查密码或信号后重试").arg(kConnectTimeoutSec));
        return;
    }

    const QString stateHint = wpaState.isEmpty() ? QStringLiteral("连接中") : wpaState;
    ui->statusLabel->setText(
        QStringLiteral("状态：%1，等待连接 %2（%3/%4s）...")
            .arg(stateHint, m_ssid)
            .arg(m_elapsedSec)
            .arg(kConnectTimeoutSec));
}

void WifiConfigDialog::setupVirtualKeyboard()
{
    // 【旧代码】本文件也在自己文件里 new 了一把独立键盘（匿名 namespace
    //           里的 static QQuickWidget），和主页/日历的键盘互抢。
    //【后果】Wi-Fi 配置弹窗和主页键盘同时存在，谁先被点谁活，
    //         另一个报 input method is not set。
    //【现在】全工程唯一那把，挂到本弹窗底部。
    HubKeyboard *kb = HubKeyboard::instance();
    kb->attach(this);
    m_keyboardWidget = kb->widget();

    // im->disconnect(this)：防重复 connect（见 note.cpp 说明）。
    QInputMethod *im = QGuiApplication::inputMethod();
    if (im) {
        im->disconnect(this);
        connect(im, &QInputMethod::visibleChanged,
                this, &WifiConfigDialog::updateVirtualKeyboardVisibility);
        connect(im, &QInputMethod::keyboardRectangleChanged,
                this, &WifiConfigDialog::updateVirtualKeyboardVisibility);
    }
}

void WifiConfigDialog::updateVirtualKeyboardVisibility()
{
    // =================================================================
    // 弹窗 310 高、键盘 290，展开逻辑和日历的 AddSchedule 一样：
    //
    // 【旧代码】
    //  1. 不判断键盘归谁，输入法一动本弹窗就跟着拉高/缩回；
    //  2. 收起时延时 15ms 再改几何 + 到点复查一次键盘——用延时
    //     补状态同步的经典坑。
    // 【现在】isShownFor 问键盘本人，m_kbExpanded 保证展开/收起
    //         各改一次几何，不再延时重试。
    // =================================================================
    const bool show = isVisible()
                      && HubKeyboard::instance()->isShownFor(this);

    if (!show) {
        // 只有键盘还挂在本页时才碰它（旧代码无条件 hide）。
        if (HubKeyboard::instance()->isAttachedTo(this) && m_keyboardWidget)
            m_keyboardWidget->hide();

        // 只有拉高过才需要恢复（防止没展开也改几何 → 闪烁）
        if (m_kbExpanded) {
            m_kbExpanded = false;
            setFixedWidth(kPopupWidth);
            setGeometry(0, 0, m_originWidth, m_originHeight);
        }
        return;
    }

    // 拉高到父窗口尺寸，键盘贴在底部。
    if (!m_kbExpanded) {
        m_kbExpanded = true;
        const int w = parentWidget() ? parentWidget()->width()  : kPopupWidth;
        const int h = parentWidget() ? parentWidget()->height()
                                     : (kPopupHeight + HubKeyboard::kHeight);
        setFixedWidth(kPopupWidth);
        setGeometry(0, 0, w, h);
    }

    if (m_keyboardWidget) {
        m_keyboardWidget->setGeometry(0, height() - HubKeyboard::kHeight,
                                      kPopupWidth, HubKeyboard::kHeight);
        m_keyboardWidget->show();
        m_keyboardWidget->raise();
    }
}

void WifiConfigDialog::cleanupKeyboard()
{
    // 【旧代码】自己手写收尾（disconnect + hide + setParent(null) + 恢复几何），
    //           在确定/取消/析构三处各写了一份。
    //【后果】三份近似代码容易改漏；键盘离开本页后的状态没人统一记账。
    //【现在】detach 一句搞定；几何恢复只在本弹窗自己的事，留在这。
    HubKeyboard::instance()->detach(this);
    m_kbExpanded = false;
    setFixedWidth(kPopupWidth);
    setGeometry(0, 0, m_originWidth, m_originHeight);
}

void WifiConfigDialog::hideEvent(QHideEvent *event)
{
    // 兜底：无论从哪条路关闭（确定/取消/等待超时/代码关闭），
    // 都会经过这里，键盘统一收尾。旧代码靠每个按钮各自收，改一漏一。
    cleanupKeyboard();
    QDialog::hideEvent(event);
}

bool WifiConfigDialog::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->passwordEdit && event) {
        // =================================================================
        // 【旧代码】只处理回车分支，点击密码框能不能弹键盘全凭运气：
        //【后果】密码框是这一页唯一的输入框，点它弹不出键盘 = 整个
        //         Wi-Fi 配置功能废掉，只能取消重进。
        //【现在】FocusIn（第一次点）+ MouseButtonRelease（键盘收起后
        //         再点）双路径保证必弹，回车提交前统一收键盘。
        // =================================================================
        if (event->type() == QEvent::FocusIn) {
            QTimer::singleShot(0, this, [this]() {
                if (!ui || !ui->passwordEdit || m_waitingConnect) return;
                HubKeyboard::instance()->showFor(this, ui->passwordEdit);
                updateVirtualKeyboardVisibility();
            });
        } else if (event->type() == QEvent::MouseButtonRelease) {
            // 焦点已在这个框里时不会再发 FocusIn，再点一下也要能弹出
            if (!m_waitingConnect) {
                HubKeyboard::instance()->showFor(this, ui->passwordEdit);
                updateVirtualKeyboardVisibility();
            }
        } else if (event->type() == QEvent::KeyPress) {
            auto *ke = static_cast<QKeyEvent *>(event);
            const int k = ke->key();
            if (k == Qt::Key_Return || k == Qt::Key_Enter || k == Qt::Key_Select) {
                if (!m_waitingConnect) {
                    cleanupKeyboard();
                    ui->okBtn->click();
                }
                return true;
            }
        }
    }
    return QDialog::eventFilter(obj, event);
}