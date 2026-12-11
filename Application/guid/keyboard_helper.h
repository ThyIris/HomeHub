#ifndef KEYBOARD_HELPER_H
#define KEYBOARD_HELPER_H

#include <QObject>
#include <QPointer>
#include <QQuickWidget>
#include <QUrl>
#include <QWidget>
#include <QGuiApplication>
#include <QApplication>   // focusWidget() 是 QApplication 的静态成员，QGuiApplication 里没有
#include <QInputMethod>
#include <QEvent>
#include <QDebug>

// =====================================================================
// 应用级“唯一一把”虚拟键盘（HubKeyboard）
// =====================================================================
// 【改造前的写法】
//   这个文件以前只提供一个函数：
//       QQuickWidget *sharedKeyboardWidget();   // 静态局部变量缓存一个键盘
//   note.cpp / calendar.cpp 用它，而 addschedule.cpp / wificonfigdialog.cpp
//   又在自己文件里另外 new 了 QQuickWidget。
//   结果：全工程同时存在 2~3 套 InputPanel（键盘面板）。
//
// 【改造前的后果】
//   Qt 里全局的输入法对象（QGuiApplication::inputMethod()）只有一个，
//   几套面板会互相抢“谁才是当前键盘”。页面一切换就有一套被顶掉，
//   它的输入法实例被释放，按键时报：
//       input method is not set
//   另外各页面自己在 setParent()/show()/hide() 键盘，时机不受控：
//   键盘还可见的时候换父窗口，InputPanel 要重新绑定输入上下文，
//   绑定期间按键也是同样报错。所以“同一段代码不同页面报不同的错”。
//
// 【现在的做法】
//   键盘只有这一把（单例 HubKeyboard），四个页面排队用；
//   “何时弹出、挂到哪、何时收回”全部由这一个类统一裁决：
//       attach(page)      页面显示时把键盘挂到页面底部
//       detach(page)      页面隐藏/析构时把键盘收起并插下来
//       showFor(page,编辑框)  先焦点后弹键盘（治 no focus）
//       hide()            收键盘，顺带清掉页面内的残留焦点
//   页面自己不再碰键盘的父子关系，只当调用方。
// =====================================================================
// 三个坑和两条报错的对应关系：
//   ① 多实例互抢          → 日志 “input method is not set”
//   ② 键盘可见时换父窗口  → 日志 “input method is not set”
//   ③ 键盘弹出时焦点为空  → 日志 “no focus to send key click”
// 下面每个函数的注释都按“旧代码 / 后果 / 新代码”三段展开。
// =====================================================================
class HubKeyboard : public QObject
{
public:
    // 键盘高度，和界面里给键盘留的白一致。
    // 旧代码：这个数字在四个 .cpp 里各定义了一份（kKeyboardHeight = 290），
    //         改一处忘三处，就会出现“有的页面避让距离和键盘真实高度对不上”。
    // 现在：全工程只有这一份，页面统一引用 HubKeyboard::kHeight。
    static constexpr int kHeight = 290;

    static HubKeyboard *instance()
    {
        static HubKeyboard s_instance;
        return &s_instance;
    }

    QQuickWidget *widget() { return m_widget; }

    // -----------------------------------------------------------------
    // attach()：页面显示时调用，把唯一的键盘挂到该页面底部。
    //
    // 旧代码（每个页面自己的 setupVirtualKeyboard 里）：
    //     m_keyboardWidget = sharedKeyboardWidget();
    //     m_keyboardWidget->setParent(this);    // 每次打开页面都执行
    //     m_keyboardWidget->hide();
    // 后果：如果此刻键盘还显示着（上个页面的键盘没来得及收），“可见状态下
    //       换父窗口”会让 InputPanel 重新绑定输入上下文，绑定期间按键
    //       就是 “input method is not set”。而且每个页面都这么干一次，
    //       时机完全不可控。
    // 现在：换父窗口前一律先 im->hide() + hide() 收干净再挂。
    // -----------------------------------------------------------------
    bool attach(QWidget *page)
    {
        if (!page) return false;
        createWidget();

        if (m_widget->parentWidget() != page) {
            // 换页面：先把输入法收起来，再换父窗口。
            // 旧代码直接 setParent(this)，不管键盘当前是否可见，导致
            // 重新绑定输入上下文期间的按键全部报 “input method is not set”。
            if (QInputMethod *im = QGuiApplication::inputMethod())
                im->hide();

            m_widget->hide();
            m_widget->setParent(page);
            m_widget->setGeometry(0, page->height() - kHeight, page->width(), kHeight);
            m_widget->hide();

            m_lastInput = nullptr;
            m_shown = false;
        }

        m_page = page;
        return true;
    }

    // -----------------------------------------------------------------
    // detach()：页面隐藏/析构时调用，把键盘从该页面摘下来。
    //
    // 旧代码（各页面的析构/取消按钮里）：
    //     if (m_keyboardWidget && m_keyboardWidget->parentWidget() == this) {
    //         m_keyboardWidget->hide();
    //         m_keyboardWidget->setParent(nullptr);
    //     }
    // 后果：逻辑分散在四份代码里，有的页面记得收键盘，有的忘了；忘收的
    //       那个页面一藏，焦点还在它里面的输入框上，输入法一直以为
    //       “还在输入”，下个页面 showFor() 时状态对不上。
    // 现在：统一走这里，页面只管一句 detach(this)，收键盘、清焦点、
    //       解除父子关系一次做完，谁也忘不了。
    // -----------------------------------------------------------------
    void detach(QWidget *page)
    {
        if (m_page != page) return;

        hide();

        m_page = nullptr;
        m_lastInput = nullptr;

        if (m_widget) {
            m_widget->hide();
            // ★ 关键：父对象置空。旧代码没置空时，页面 delete 会把键盘
            //   （页面的子控件）一起带走，下个页面用到的就是野指针，
            //   现在键盘永远属于 HubKeyboard，页面生死与它无关。
            m_widget->setParent(nullptr);
        }
    }

    bool isAttachedTo(QWidget *page) const { return m_page == page; }

    // -----------------------------------------------------------------
    // “键盘现在是否显示在本页”的状态。
    //
    // 旧代码用 QInputMethod::isVisible() 判断，但它经常和实际不同步
    // （状态更新时机在嵌入式后端上不保证及时），于是出现
    // “键盘明明在屏幕上，代码以为它藏了” → 页面乱动边距/键盘乱藏。
    // 现在由本类自己记 m_shown，谁弹的谁记，不再依赖外部状态。
    // -----------------------------------------------------------------
    bool isShownFor(QWidget *page) const { return m_page == page && m_shown; }

    // -----------------------------------------------------------------
    // showFor()：在某个输入控件上弹键盘。四个页面弹键盘只能走这个入口。
    //
    // 旧代码（两种写法都有）：
    //     ui->passwordEdit->setFocus();          // 只给焦点，不弹键盘
    //     QGuiApplication::inputMethod()->show();// 只弹键盘，不管焦点
    // 后果：第二种就是 “no focus to send key click” 的直接来源——
    //       键盘出来了，但没有任何焦点控件接收按键，按键全部丢掉。
    //       页面切换后尤甚：旧页面藏了、焦点已失效、键盘却还开着。
    // 现在：顺序固定为“先验证→再落户焦点→再弹键盘”，焦点没落户
    //       就直接不弹（返回 false），从源头杜绝“有键盘没目标”。
    // -----------------------------------------------------------------
    bool showFor(QWidget *page, QWidget *input)
    {
        if (!page || !input) return false;
        // 防御三连：页面/输入控件可见且可用，才允许弹。
        // 旧代码没有这些检查，日历页曾把键盘弹给一个平时隐藏的内部控件，
        // 按键全部石沉大海。
        if (!page->isVisible() || !input->isVisible() || !input->isEnabled())
            return false;
        if (input->window() != page)     // 不是本页的输入框，别乱弹
            return false;

        if (!attach(page)) return false;

        // ★ 核心动作：先把焦点落到输入框。
        // 虚拟键盘的每个按键都要发给“当前焦点控件”；焦点不在输入框上，
        // 按键就报 “no focus to send key click” 并丢弃。
        // 旧代码只 im->show() 不落户焦点，就是这条报错的直接来源。
        if (!input->hasFocus())
            input->setFocus(Qt::MouseFocusReason);
        if (!input->hasFocus())
            return false;   // 焦点实在进不去（只读框等）就不弹，别制造哑键盘

        m_lastInput = input;

        if (m_widget) {
            const int h = qMin(kHeight, page->height());
            m_widget->setGeometry(0, page->height() - h, page->width(), h);
            m_widget->show();
            m_widget->raise();
        }

        if (QInputMethod *im = QGuiApplication::inputMethod())
            im->show();

        m_shown = true;
        return true;
    }

    // -----------------------------------------------------------------
    // hide()：收键盘。页面返回、弹窗关闭、回车提交时都要调它。
    //
    // 旧代码只做 im->hide()，不清页面内的焦点。
    // 后果：焦点留在已隐藏页面的输入框上，输入法认为“还在输入”；
    //       下次 showFor() 时状态对不上，键盘弹不出来或弹出来没反应。
    // 现在：收键盘 + 藏容器 + 清残留焦点三步一次做完。
    // -----------------------------------------------------------------
    void hide()
    {
        m_shown = false;

        if (QInputMethod *im = QGuiApplication::inputMethod())
            im->hide();

        if (m_widget)
            m_widget->hide();

        // ★ 旧代码不清理焦点：页面藏了但输入框还“拿着”焦点，
        //   输入法会一直认为还有输入目标，状态就卡住了。
        //   这里把本页控件的焦点清掉，下个页面从头开始。
        if (QWidget *fw = QApplication::focusWidget()) {
            if (m_page && (fw == m_page || m_page->isAncestorOf(fw)))
                fw->clearFocus();
        }
    }

protected:
    // -----------------------------------------------------------------
    // 给键盘容器装的事件过滤器。
    //
    // 触发场景：键盘开着的时候，用户误碰了旁边某个按钮（按钮会抢焦点），
    // 随后继续点键盘按键 —— 此时焦点在按钮上而不再是输入框上，
    // 虚拟键盘报 “no focus to send key click” 并把这次按键丢掉。
    //
    // 现在在“按下键盘”这个事件还没到 QML 之前，先把焦点还给上一次
    // 活跃的输入框（m_lastInput），按键就有地方送了。
    // 旧代码完全没有这层兜底，所以“按两下才生效一下”时隐时现。
    // -----------------------------------------------------------------
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        // 手指点在键盘上时，如果焦点已经被别的控件拿走，虚拟键盘会报
        // “no focus to send key click” 并且这次按键直接丢掉。
        // 这里在按键被 QML 处理之前，把焦点还给上一次的输入框。
        if (m_widget && obj == m_widget) {
            const QEvent::Type t = event->type();
            if (t == QEvent::MouseButtonPress || t == QEvent::TouchBegin) {
                if (m_lastInput && m_page
                    && m_lastInput->isVisible() && m_lastInput->isEnabled()
                    && m_lastInput->window() == m_page
                    && !m_lastInput->hasFocus()) {
                    m_lastInput->setFocus(Qt::OtherFocusReason);
                }
            }
        }
        return QObject::eventFilter(obj, event);
    }

private:
    HubKeyboard() : QObject(nullptr) {}
    Q_DISABLE_COPY(HubKeyboard)

    // -----------------------------------------------------------------
    // 监听全局输入法的 visibleChanged：输入法自己收起时（焦点被按钮抢走、
    // 回车提交等场景），同步清掉本类的“已显示”状态并藏起容器。
    //
    // 旧代码：每个页面自己 connect 这个信号，四个页面四个回调互相干扰。
    // 现在：只有键盘的真正主人（本类）监听一次，页面不再各自接手。
    // -----------------------------------------------------------------
    void ensureInputMethodConnection()
    {
        if (m_imConnected) return;

        if (QInputMethod *im = QGuiApplication::inputMethod()) {
            connect(im, &QInputMethod::visibleChanged, this, [this]() {
                QInputMethod *imNow = QGuiApplication::inputMethod();
                if (imNow && imNow->isVisible()) {
                    // 焦点确实在己方页面的输入框里，才认为是自己的键盘
                    QWidget *fw = QApplication::focusWidget();
                    if (m_page && fw && (fw == m_page || m_page->isAncestorOf(fw)))
                        m_shown = true;
                    return;
                }
                m_shown = false;
                if (m_widget)
                    m_widget->hide();
            });
            m_imConnected = true;
        }
    }

    // -----------------------------------------------------------------
    // 创建那把唯一的键盘容器。只创建一次，之后永久复用。
    //
    // 旧代码：每个页面第一次用时都各自 new 一个（共 3 个实例），
    //       互相抢“谁是当前键盘”。
    // 现在：只在这创建一次；几个防御性设置是旧代码漏掉的关键：
    //   setFocusPolicy(NoFocus)      —— 键盘自己绝不能抢输入框焦点，
    //                                    否则你一点键盘，焦点就从输入框
    //                                    跳到键盘上，按键不知道送谁。
    //   WA_ShowWithoutActivating     —— 键盘显示时不激活窗口本身，
    //                                    避免抢走所属页面的激活状态。
    // -----------------------------------------------------------------
    void createWidget()
    {
        if (m_widget) return;

        ensureInputMethodConnection();

        m_widget = new QQuickWidget();        // 先无父创建，之后按页面挂载
        m_widget->setResizeMode(QQuickWidget::SizeRootObjectToView);
        m_widget->setClearColor(Qt::transparent);
        m_widget->setFocusPolicy(Qt::NoFocus);                    // 键盘绝不能抢输入框焦点
        m_widget->setAttribute(Qt::WA_ShowWithoutActivating, true);
        m_widget->setSource(QUrl(QStringLiteral("qrc:/KeyboardPanel.qml")));
        m_widget->installEventFilter(this);
        m_widget->hide();

        if (m_widget->status() == QQuickWidget::Error)
            qWarning() << "[HubKeyboard] KeyboardPanel.qml load failed";
    }

    QPointer<QQuickWidget> m_widget;
    QPointer<QWidget>      m_page;
    QPointer<QWidget>      m_lastInput;
    bool                   m_shown = false;
    bool                   m_imConnected = false;
};

#endif // KEYBOARD_HELPER_H