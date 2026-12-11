#include "addschedule.h"
#include "ui_addschedule.h"

#include <QTime>
#include <QTimer>
#include <QAbstractItemView>
#include <QScroller>
#include <QKeyEvent>
#include <QGuiApplication>
#include <QInputMethod>
#include <QQuickWidget>

#include "../keyboard_helper.h"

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

AddSchedule::AddSchedule(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::AddSchedule)
{
    ui->setupUi(this);

    configureComboScroller(ui->hourCombo);
    configureComboScroller(ui->minuteCombo);
    configureComboScroller(ui->secondCombo);

    for (int h = 0; h < 24; ++h)
        ui->hourCombo->addItem(QString("%1").arg(h, 2, 10, QChar('0')));
    for (int m = 0; m < 60; ++m)
        ui->minuteCombo->addItem(QString("%1").arg(m, 2, 10, QChar('0')));
    for (int s = 0; s < 60; ++s)
        ui->secondCombo->addItem(QString("%1").arg(s, 2, 10, QChar('0')));

    QTime now = QTime::currentTime();
    ui->hourCombo->setCurrentIndex(now.hour());
    ui->minuteCombo->setCurrentIndex(now.minute());
    ui->secondCombo->setCurrentIndex(0);

    connect(ui->okBtn, &QPushButton::clicked, this, [this]() {
        const QString text = ui->infoEdit->text().trimmed();
        if (!text.isEmpty()) {
            emit scheduleConfirmed(selectedTime(), text);
        }
        // 【旧代码】确定/取消里各自手写一大段键盘收尾：
        //     im->disconnect(this); im->hide();
        //     if (m_keyboardWidget->parentWidget() == this) { hide; setParent(nullptr); }
        //【后果】两处代码一样又容易改一漏一，而且 close() 后还会走
        //         hideEvent，收两次互相冲突。
        //【现在】close() 触发 hideEvent → detach()，只收一次。
        close();
    });

    connect(ui->cancelBtn, &QPushButton::clicked, this, [this]() {
        close();
    });

    ui->infoEdit->installEventFilter(this);

    origin_width = width();
    origin_height = height();

    // ★ 初始化虚拟键盘
    setupVirtualKeyboard();
}

AddSchedule::~AddSchedule()
{
    // 【旧代码】自己判断键盘父子关系再收（同其它页面）；
    //【现在】统一 detach。见 note.cpp 同位置注释。
    HubKeyboard::instance()->detach(this);
    if (QInputMethod *im = QGuiApplication::inputMethod()) {
        im->disconnect(this);
    }
    delete ui;
}

// ==================== 虚拟键盘 ====================

void AddSchedule::setupVirtualKeyboard()
{
    // 【旧代码】本文件自己在匿名 namespace 里 new 了一把独立键盘：
    //     QQuickWidget *sharedKeyboardWidget() { static QQuickWidget *s_kb; ... }
    //【后果】全工程有三把键盘互相抢（详见 note.cpp / keyboard_helper.h），
    //         本弹窗是重灾区：弹窗键盘和主页键盘一起开，必报错。
    //【现在】用全工程唯一的那把，挂到本弹窗底部。
    HubKeyboard *kb = HubKeyboard::instance();
    kb->attach(this);
    m_keyboardWidget = kb->widget();

    // im->disconnect(this)：防重复 connect（页面开关多次会叠加回调）。
    QInputMethod *im = QGuiApplication::inputMethod();
    if (im) {
        im->disconnect(this);
        connect(im, &QInputMethod::visibleChanged,
                this, &AddSchedule::updateVirtualKeyboardVisibility);
        connect(im, &QInputMethod::keyboardRectangleChanged,
                this, &AddSchedule::updateVirtualKeyboardVisibility);
    }
}

void AddSchedule::updateVirtualKeyboardVisibility()
{
    // =================================================================
    // 弹窗只有 310 高，键盘 290，不拉高整个弹窗就会把输入遮住。
    //
    // 【旧代码】两个问题：
    //  1. “要不要展开”的判断依赖 QInputMethod 的状态信号，
    //     但没判断键盘归谁：别的页面（比如里面的记事本）弹键盘，
    //     触发本函数把自己也拉高。
    //  2. 收起时先延时 10ms 再改几何，到点后还要再查一次键盘
    //     是否藏了——典型的用延时补状态同步的坑。
    // 【现在】
    //  1. isShownFor(this) 直接问键盘本人“你是不是开在本页”；
    //  2. m_kbExpanded 标记“展开过没有”，展开/收起各改一次几何，
    //     不再延时重试。
    // =================================================================
    const bool show = isVisible()
                      && HubKeyboard::instance()->isShownFor(this);

    if (!show) {
        // 注意条件：只有键盘还挂在本页时才碰它。
        // 【旧代码】无条件 hide，可能把别的页面正在用的键盘藏掉。
        if (HubKeyboard::instance()->isAttachedTo(this) && m_keyboardWidget)
            m_keyboardWidget->hide();

        // 键盘收了 → 把弹窗恢复成原来的 1024x310。
        // 只有“拉高过”（m_kbExpanded）才需要恢复，
        // 避免没展开时也改几何造成闪烁（旧代码每次都改）。
        if (m_kbExpanded) {
            m_kbExpanded = false;
            const int w = origin_width  > 0 ? origin_width  : width();
            const int h = origin_height > 0 ? origin_height : height();
            setGeometry(0, 0, w, h);
        }
        return;
    }

    // 拉高到父窗口（1024x600）的整个尺寸，键盘贴在底部。
    if (!m_kbExpanded) {
        m_kbExpanded = true;
        const int w = parentWidget() ? parentWidget()->width()  : width();
        const int h = parentWidget() ? parentWidget()->height() : height();
        setGeometry(0, 0, w, h);
    }

    if (m_keyboardWidget) {
        m_keyboardWidget->setGeometry(0, height() - HubKeyboard::kHeight,
                                      width(), HubKeyboard::kHeight);
        m_keyboardWidget->show();
        m_keyboardWidget->raise();
    }
}

void AddSchedule::hideEvent(QHideEvent *event)
{
    // 【旧代码】弹窗 hide 时没有处理键盘的收尾，靠确定/取消按钮里
    // 各自手写收尾（改一漏一就出事）。
    //【现在】无论从哪条路关闭（确定/取消/代码 close），都会走到这，
    //         键盘统一 detach。
    HubKeyboard::instance()->detach(this);
    QDialog::hideEvent(event);
}

// ==================== 原有逻辑 ====================

QTime AddSchedule::selectedTime() const
{
    return QTime(ui->hourCombo->currentIndex(),
                 ui->minuteCombo->currentIndex(),
                 ui->secondCombo->currentIndex());
}

QString AddSchedule::info() const
{
    return ui->infoEdit->text();
}

bool AddSchedule::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == ui->infoEdit) {
        // =================================================================
        // 【旧代码】只处理了回车。点击输入框的分支没有：
        //【后果】点输入框能不能弹键盘，完全看输入法自己会不会响应
        //         焦点（嵌入式上不可靠），经常点了没反应。
        //【现在】FocusIn（第一次点）和 MouseButtonRelease
        //         （焦点已在框里、键盘被收起后再点）都能可靠弹键盘。
        // =================================================================
        if (event->type() == QEvent::FocusIn) {
            // 延迟一拍弹：等 FocusIn 处理完，焦点状态稳定后再动键盘
            QTimer::singleShot(0, this, [this]() {
                HubKeyboard::instance()->showFor(this, ui->infoEdit);
                updateVirtualKeyboardVisibility();   // 顺手把弹窗拉高
            });
        } else if (event->type() == QEvent::MouseButtonRelease) {
            // 焦点已在这个框里时不会再发 FocusIn，再点一下也要能弹出
            HubKeyboard::instance()->showFor(this, ui->infoEdit);
            updateVirtualKeyboardVisibility();
        } else if (event->type() == QEvent::KeyPress) {
            auto *ke = static_cast<QKeyEvent *>(event);
            if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
                // 【旧代码】只 im->hide() 就去点确定。
                //【后果】焦点还停在输入框上，确定按钮 click 后
                //         键盘状态和焦点打架。
                //【现在】统一走 hide()：收键盘并清焦点。
                HubKeyboard::instance()->hide();
                ui->okBtn->click();
                return true;
            }
        }
    }
    return QDialog::eventFilter(obj, event);
}