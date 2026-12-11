#include "calendar.h"
#include "ui_calendar.h"
#include "addschedule.h"
#include <QDir>
#include <QFile>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QListWidgetItem>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QScroller>
#include <QLocale>
#include <algorithm>
#include <utility>
#include <QKeyEvent>
#include <QSpinBox>
#include <QLineEdit>
#include <QGuiApplication>
#include <QInputMethod>
#include <QQuickWidget>

#include "../keyboard_helper.h"
#include "../../common/hub.h"
#include "../../common/hub_log.h"
#include "../../common/jsonrpc.h"

extern int guid_socket_fd;
extern sqlite3 *db;

#define EXPIRE_SECS    (365LL * 24 * 3600)
#define TRIGGER_WINDOW 60

// 键盘高度见 HubKeyboard::kHeight

Calendar::Calendar(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Calendar)
{
    ui->setupUi(this);

    QDir dir(QString(SCHEDULE_DIR));
    if (!dir.exists()) QDir().mkpath(QString(SCHEDULE_DIR));

    loadFromFile();

    connect(ui->calendarWidget, &QCalendarWidget::selectionChanged,
            this, &Calendar::onDateChanged);

    connect(ui->addButton, &QPushButton::clicked,
            this, &Calendar::onAddClicked);

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        if (parent) parent->show();
        hide();
    });

    QScroller::grabGesture(ui->scheduleList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->scheduleList->viewport(), QScroller::LeftMouseButtonGesture);

    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &Calendar::onTick);
    m_timer->start();

    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(300);
    connect(m_longPressTimer, &QTimer::timeout,
            this, &Calendar::onLongPressTimeout);

    ui->scheduleList->viewport()->installEventFilter(this);

    ui->calendarWidget->setSelectedDate(QDate::currentDate());
    ui->calendarWidget->installEventFilter(this);

    // 【新增的关键代码】QCalendarWidget 的年份/月份输入框不暴露出来，
    // 它藏在日历内部（QSpinBox 里的 QLineEdit）。
    // 【旧代码】只给日历整体装了过滤器，点进年份框时页面根本不知道，
    //         键盘弹不出来；于是后来又在别处补了一句“强行抢焦点”
    //         给那个平时隐藏的内部框（见下面 updateVirtualKeyboardVisibility），
    //         反而制造了 no focus 报错。
    // 【现在】把日历内部所有 QLineEdit 找出来逐个装过滤器，
    //         “用户点谁”能被正常监听到，不需要任何抢焦点的骚操作。
    const auto edits = ui->calendarWidget->findChildren<QLineEdit *>();
    for (QLineEdit *e : edits) {
        if (e) e->installEventFilter(this);
    }

    onDateChanged();

    // ★ 初始化虚拟键盘
    setupVirtualKeyboard();
}

Calendar::~Calendar()
{
    if (m_timer)          m_timer->stop();
    if (m_longPressTimer) m_longPressTimer->stop();

    // 见 note.cpp 同位置注释：键盘的收尾统一交给 HubKeyboard。
    // 【旧代码】自己判断 parentWidget() 是不是 this 再收。
    HubKeyboard::instance()->detach(this);
    if (QInputMethod *im = QGuiApplication::inputMethod()) {
        im->disconnect(this);
    }

    saveToFile();
    delete ui;
}

// ==================== 虚拟键盘 ====================

void Calendar::setupVirtualKeyboard()
{
    // 【旧代码】m_keyboardWidget = sharedKeyboardWidget(); setParent(this);
    //【后果】全工程多把键盘互抢（同 note.cpp 的说明）。
    //【现在】把唯一的键盘挂到本页底部。
    // 另外：构造函数里就 attach 是安全的，attach 内部不会弹键盘，
    // 只是登记归属；真正弹出必须走 showFor()。
    HubKeyboard *kb = HubKeyboard::instance();
    kb->attach(this);
    m_keyboardWidget = kb->widget();

    QInputMethod *im = QGuiApplication::inputMethod();
    if (im) {
        im->disconnect(this);
        connect(im, &QInputMethod::visibleChanged,
                this, &Calendar::updateVirtualKeyboardVisibility);
        connect(im, &QInputMethod::keyboardRectangleChanged,
                this, &Calendar::updateVirtualKeyboardVisibility);
    }
}

void Calendar::updateVirtualKeyboardVisibility()
{
    // =================================================================
    // 【旧代码】
    //   1. 不判断键盘归属，输入法一有动静本页就动键盘；
    //   2. 隐藏时还要 setFocus 到日历内部的年份编辑框：
    //        findChild<QLineEdit*>("qt_spinbox_lineedit")->setFocus()
    //      那个控件平时是藏着的！把焦点塞给一个隐藏控件，
    //      键盘的按键找不到接收者 → no focus to send key click。
    //【后果】日历页是两个报错里最活跃的重灾区。
    //【现在】
    //   1. isShownFor(this) 确认“键盘真在本页显示”才动；
    //   2. 完全不抢焦点——谁被点击谁拿焦点，由 eventFilter 里的
    //      showFor() 落户。
    // =================================================================
    const bool ownsKeyboard = isVisible()
                              && HubKeyboard::instance()->isShownFor(this);

    if (!ownsKeyboard) {
        // 只在“键盘还挂在本页”时才碰它；挂在别人身上时一动不动。
        // 【旧代码】无条件 hide，会把其他页面正在用的键盘藏掉。
        if (HubKeyboard::instance()->isAttachedTo(this) && m_keyboardWidget)
            m_keyboardWidget->hide();
        return;
    }

    // 【旧代码】这里还有一段 findChild(\"qt_spinbox_lineedit\")->setFocus()，
    // 强行把焦点塞给日历内部平时隐藏的年份框，是 no focus 的直接制造者。
    // 那段已删，现在只负责摆位置。
    if (m_keyboardWidget) {
        m_keyboardWidget->setGeometry(0, height() - HubKeyboard::kHeight,
                                      width(), HubKeyboard::kHeight);
        m_keyboardWidget->show();
        m_keyboardWidget->raise();
    }
}

void Calendar::hideEvent(QHideEvent *event)
{
    // 【旧代码】只 m_keyboardWidget->hide()，不解除父子关系。
    //【后果】键盘还记着“我在日历页”，下次回日历页时状态错乱。
    //【现在】统一 detach，收键盘、清焦点、解除父子关系。
    HubKeyboard::instance()->detach(this);
    QDialog::hideEvent(event);
}

// ==================== 原有逻辑（不变）====================

void Calendar::loadFromFile()
{
    m_items.clear();

    QFile f(QString(SCHEDULE_DIR) + "/" + SCHEDULE_FILE);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    const QByteArray data = f.readAll();
    f.close();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray()) return;

    const QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        if (!v.isObject()) continue;
        const QJsonObject obj = v.toObject();
        ScheduleItem item;
        item.datetime  = QDateTime::fromString(obj.value("datetime").toString(), Qt::ISODate);
        item.info      = obj.value("info").toString();
        item.triggered = false;
        if (item.datetime.isValid() && !item.info.isEmpty()) {
            m_items.append(item);
        }
    }

    std::sort(m_items.begin(), m_items.end(),
              [](const ScheduleItem &a, const ScheduleItem &b){
                  return a.datetime < b.datetime;
              });
}

void Calendar::saveToFile()
{
    QJsonArray arr;
    for (const ScheduleItem &item : std::as_const(m_items)) {
        QJsonObject obj;
        obj["datetime"] = item.datetime.toString(Qt::ISODate);
        obj["info"]     = item.info;
        arr.append(obj);
    }

    QFile f(QString(SCHEDULE_DIR) + "/" + SCHEDULE_FILE);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return;

    f.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
    f.close();
}

void Calendar::refreshList()
{
    ui->scheduleList->clear();

    const QDate selected = ui->calendarWidget->selectedDate();

    const QString wd = QLocale(QLocale::Chinese, QLocale::China)
                           .dayName(selected.dayOfWeek(), QLocale::ShortFormat);
    ui->dateTitleLabel->setText(
        QString("%1年%2月%3日  %4")
            .arg(selected.year())
            .arg(selected.month())
            .arg(selected.day())
            .arg(wd));

    int count = 0;
    for (int i = 0; i < m_items.count(); ++i) {
        const ScheduleItem &item = m_items.at(i);
        if (item.datetime.date() != selected) continue;

        const QString text = item.datetime.toString("HH:mm:ss")
                             + "   " + item.info;
        auto *lwItem = new QListWidgetItem(text);
        lwItem->setData(Qt::UserRole, i);
        ui->scheduleList->addItem(lwItem);
        ++count;
    }

    if (count == 0) {
        auto *empty = new QListWidgetItem("（当天暂无日程）");
        empty->setFlags(Qt::NoItemFlags);
        empty->setForeground(QColor(0x98, 0xA2, 0xB3));
        ui->scheduleList->addItem(empty);
    }
}

QString Calendar::formatTimeLabel(const QDateTime &dt) const
{
    return dt.toString("HH:mm:ss");
}

void Calendar::onDateChanged()
{
    refreshList();
}

void Calendar::onAddClicked()
{
    const QDate selected = ui->calendarWidget->selectedDate();
    if (!selected.isValid())
        return;

    auto *dlg = new AddSchedule(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowModality(Qt::WindowModal);

    QPoint pos = QPoint(0, 0);
    dlg->move(pos);

    connect(dlg, &AddSchedule::scheduleConfirmed, this,
            [this, selected](const QTime &time, const QString &info) {
                addSchedule(QDateTime(selected, time), info);
            });

    dlg->show();
}

void Calendar::addSchedule(const QDateTime &datetime, const QString &info)
{
    if (!datetime.isValid() || info.trimmed().isEmpty())
        return;

    ScheduleItem item;
    item.datetime  = datetime;
    item.info      = info;
    item.triggered = false;
    m_items.append(item);

    std::sort(m_items.begin(), m_items.end(),
              [](const ScheduleItem &a, const ScheduleItem &b){
                  return a.datetime < b.datetime;
              });

    saveToFile();
    refreshList();
}

QList<ScheduleItem> Calendar::allSchedules() const
{
    return m_items;
}

void Calendar::onTick()
{
    const QDateTime now = QDateTime::currentDateTime();
    bool modified = false;

    for (int i = m_items.count() - 1; i >= 0; --i) {
        ScheduleItem &item = m_items[i];

        if (item.datetime.secsTo(now) > EXPIRE_SECS) {
            m_items.removeAt(i);
            modified = true;
            continue;
        }

        if (!item.triggered && item.datetime <= now) {
            const qint64 diff = item.datetime.secsTo(now);
            if (diff <= TRIGGER_WINDOW) {
                int ret;
                ret = CJson_SocketSend(CTRLD_ASPPRO_OBJECT_NAME, CTRLD_ACTION_SEND_COMMAND, ASPPRO_CMD_SCHEDULE, false, guid_socket_fd, HUBCORE_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "Failed to send to guid_cmd socket", true, db);
                }
                // qDebug() << "日程提醒：" << item.datetime << item.info;
            }
            item.triggered = true;
            modified = true;
        }
    }

    if (modified)
        saveToFile();
}

void Calendar::onLongPressTimeout()
{
    if (!m_pressedItem) return;

    const int containerIdx = m_pressedItem->data(Qt::UserRole).toInt();
    m_pressedItem = nullptr;

    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setStyleSheet(R"(
            QMenu { background-color: #FFFFFF; border: 2px solid #E4E7EC;
                    border-radius: 16px; padding: 6px; }
            QMenu::item { font-size: 16px; padding: 8px 16px;
                          color: #1E2A38; border-radius: 12px; }
            QMenu::item:selected { background-color: #EBF2FE; color: #1E2A38; }
    )");

    QAction *deleteAction = menu->addAction(QStringLiteral("删除"));
    connect(deleteAction, &QAction::triggered, this, [this, containerIdx]() {
        if (containerIdx >= 0 && containerIdx < m_items.count()) {
            m_items.removeAt(containerIdx);
            saveToFile();
        }
        refreshList();
    });

    menu->exec(m_pressGlobalPos);
}

bool Calendar::eventFilter(QObject *obj, QEvent *event)
{
    // =================================================================
    // 【新增的关键分支】日历内部可编辑的控件（年份/月份输入框）
    // 拿到焦点 / 被点击时，把键盘叫出来。
    //
    // 【旧代码】这里完全没有这个分支，只有“强行抢焦点”那条邪路
    // （见上面 updateVirtualKeyboardVisibility 注释）。
    //【后果】点年份框要么键盘不弹，要么弹了按键没反应（no focus）。
    //【现在】正规的“用户点谁给谁弹”的路径。
    // =================================================================
    if (auto *le = qobject_cast<QLineEdit *>(obj)) {
        if (event->type() == QEvent::FocusIn && le->isVisible() && le->isEnabled()) {
            // singleShot(0)：等 FocusIn 事件处理完再弹，赶下一轮事件循环，
            // 避免在事件中途改焦点把事件本身弄丢。
            QTimer::singleShot(0, this, [this, le]() {
                HubKeyboard::instance()->showFor(this, le);
            });
        } else if (event->type() == QEvent::MouseButtonRelease
                   && le->isVisible() && le->isEnabled()) {
            // 焦点已经在这个框里时不会再发 FocusIn，再点一下也要能弹出
            //（旧代码没有这个兜底，键盘收起后焦点还在框里时永远弹不回来）
            HubKeyboard::instance()->showFor(this, le);
        }
    }

    if (obj == ui->scheduleList->viewport()) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me->button() == Qt::LeftButton) {
                m_pressedItem = ui->scheduleList->itemAt(me->position().toPoint());
                if (m_pressedItem && !(m_pressedItem->flags() & Qt::ItemIsSelectable)) {
                    m_pressedItem = nullptr;
                }
                if (m_pressedItem) {
                    m_pressGlobalPos = me->globalPosition().toPoint();
                    m_longPressTimer->start();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            if (m_longPressTimer->isActive()) {
                m_longPressTimer->stop();
                m_pressedItem = nullptr;
            }
        }
    }
    else if (event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
            // 【旧代码】只 clearFocus()。
            //【后果】焦点空了键盘还开着，下一下按键盘就报
            //         no focus to send key click。
            //【现在】清焦点和收键盘成对执行。
            QWidget *fw = QApplication::focusWidget();
            if (fw) fw->clearFocus();
            HubKeyboard::instance()->hide();
            return true;
        }
    }

    return QDialog::eventFilter(obj, event);
}

void Calendar::refreshDate()
{
    ui->calendarWidget->setSelectedDate(QDate::currentDate());
}