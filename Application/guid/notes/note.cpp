// ==================== note.cpp ====================
#include "note.h"
#include "ui_note.h"

#include <QScroller>
#include <QQuickWidget>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QInputMethod>
#include <QTimer>
#include <QLayout>

#include "../keyboard_helper.h"
#include "../../common/hub.h"

Note::Note(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Note)
{
    ui->setupUi(this);

    QScroller::grabGesture(ui->noteList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->noteList->viewport(), QScroller::LeftMouseButtonGesture);
    QScroller::grabGesture(ui->contentEdit->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->contentEdit->viewport(), QScroller::LeftMouseButtonGesture);

    connect(ui->backButton, &QPushButton::clicked, this, [this, parent](){
        saveCurrentNote();
        if (parent) parent->show();
        this->hide();
    });

    connect(ui->noteList, &QListWidget::itemClicked,
            this, &Note::onNoteItemClicked);
    connect(ui->newNoteButton, &QPushButton::clicked,
            this, &Note::onNewNoteClicked);

    ui->contentEdit->installEventFilter(this);
    // connect(ui->contentEdit, &QTextEdit::selectionChanged, this, [this]() {
    //     if (!ui || !ui->contentEdit) return;
    //     QTextCursor cur = ui->contentEdit->textCursor();
    //     if (cur.hasSelection()) {
    //         const bool blocked = ui->contentEdit->blockSignals(true);
    //         cur.clearSelection();
    //         ui->contentEdit->setTextCursor(cur);
    //         ui->contentEdit->blockSignals(blocked);
    //     }
    // });

    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(300);
    connect(m_longPressTimer, &QTimer::timeout, this, [this](){
        if (!m_pressedItem) return;

        QListWidgetItem *targetItem = m_pressedItem;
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

        QAction *deleteAction = menu->addAction("删除");
        connect(deleteAction, &QAction::triggered, this, [this, targetItem]() {
            if (!targetItem) return;
            const QString fileName = targetItem->data(Qt::UserRole).toString();
            const QString filePath = QString(NOTES_DIR) + "/" + fileName;

            if (filePath == m_currentFilePath) {
                m_currentTitle.clear();
                m_currentFilePath.clear();
                m_currentWritable = false;
                ui->titleEdit->clear();
                ui->contentEdit->clear();
                hideEditArea();
            }
            QFile::remove(filePath);
            const int row = ui->noteList->row(targetItem);
            if (row >= 0) delete ui->noteList->takeItem(row);
        });

        menu->exec(m_pressGlobalPos);
    });
    ui->noteList->viewport()->installEventFilter(this);
    ui->contentEdit->viewport()->installEventFilter(this);

    connect(ui->titleEdit, &QLineEdit::editingFinished,
            this, &Note::onTitleEditingFinished);

    // QInputMethod *im = QGuiApplication::inputMethod();
    // if (im) {
    //     connect(im, &QInputMethod::visibleChanged,
    //             this, &Note::updateKeyboardAvoidance);
    //     connect(im, &QInputMethod::keyboardRectangleChanged,
    //             this, &Note::updateKeyboardAvoidance);
    // }

    ui->titleEdit->installEventFilter(this);

    // ★ 初始化键盘（作为 Note 的子控件）
    setupVirtualKeyboard();
}

Note::~Note()
{
    // 【旧代码】析构里手动判断键盘的父对象是不是自己再收键盘。
    // 【后果】忘记收的页面会遗留“键盘还以为在本页”的状态。
    // 【现在】一句 detach 交给 HubKeyboard 统一处理：收键盘、清焦点、
    //         解除父子关系，页面只管报自己的名字（this）。
    HubKeyboard::instance()->detach(this);
    if (QInputMethod *im = QGuiApplication::inputMethod()) {
        im->disconnect(this);
    }
    delete ui;
}

// ==================== 虚拟键盘 ====================

void Note::setupVirtualKeyboard()
{
    // 【旧代码】本文件自己 new / 共享一把键盘，然后 setParent(this)：
    //     m_keyboardWidget = sharedKeyboardWidget();
    //     m_keyboardWidget->setParent(this);
    //     m_keyboardWidget->hide();
    // 【后果】全工程有三把键盘（本页一把、日历一把、两个弹窗又两把），
    //         互相抢“当前键盘”，页面一切换就报 input method is not set。
    // 【现在】只从 HubKeyboard 那里把唯一的键盘“挂”到本页底部，
    //         attach() 内部保证先收干净再挂，不会在可见状态下换父窗口。
    HubKeyboard *kb = HubKeyboard::instance();
    kb->attach(this);
    m_keyboardWidget = kb->widget();   // 拿引用只是为了后面摆位置，不是拥有它

    // 输入法状态监听：im->disconnect(this) 先断掉本页旧连接，
    // 防止重复 connect（旧代码页面开关多次后会叠加多个回调，
    // 键盘一弹一收本页被叫 N 次，避让逻辑来回抽搐）。
    QInputMethod *im = QGuiApplication::inputMethod();
    if (im) {
        im->disconnect(this);
        connect(im, &QInputMethod::visibleChanged,
                this, &Note::updateKeyboardAvoidance);
        connect(im, &QInputMethod::keyboardRectangleChanged,
                this, &Note::updateKeyboardAvoidance);
    }
}

// ==================== 原有业务逻辑（保持原样）====================

void Note::initFileSystem()
{
    QDir dir(QString(NOTES_DIR));
    if (!dir.exists()) QDir().mkpath(QString(NOTES_DIR));
}

void Note::hideEditArea()
{
    ui->titleEdit->hide();
    ui->divider->hide();
    ui->contentEdit->hide();
}

void Note::loadNoteFiles()
{
    ui->noteList->clear();
    QDir dir(QString(NOTES_DIR));
    QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    for (const QFileInfo &fi : std::as_const(files)) {
        const QString suffix = fi.suffix();
        if (!suffix.isEmpty()
            && suffix.compare("txt", Qt::CaseInsensitive) != 0) continue;

        QString displayName = suffix.isEmpty() ? fi.fileName()
                                               : fi.completeBaseName();
        auto *item = new QListWidgetItem(displayName);
        item->setData(Qt::UserRole, fi.fileName());
        ui->noteList->addItem(item);
    }
}

void Note::onNoteItemClicked(QListWidgetItem *item)
{
    if (!item) return;
    saveCurrentNote();
    const QString fileName = item->data(Qt::UserRole).toString();
    const QString filePath = QString(NOTES_DIR) + "/" + fileName;
    openNote(item->text(), filePath);
}

void Note::openNote(const QString &title, const QString &filePath)
{
    m_currentTitle    = title;
    m_currentFilePath = filePath;
    m_currentWritable = false;

    QFile f(filePath);
    bool writable = f.open(QIODevice::ReadWrite | QIODevice::Text);

    QString content;
    if (writable || f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&f);
        in.setEncoding(QStringConverter::Utf8);
        content = in.readAll();
        f.close();
    }
    m_currentWritable = writable;

    if (m_currentWritable) {
        ui->titleEdit->setText(title);
        ui->titleEdit->setReadOnly(false);
        ui->contentEdit->setPlainText(content);
        ui->contentEdit->setReadOnly(false);
    } else {
        // 【旧代码】打开只读笔记时什么都不做，键盘可能还开着。
        // 【后果】只读框收不进输入，键盘却还开着——按键送到一个
        //         不接收输入的控件上，轻则没反应，重则报 no focus。
        // 【现在】先把键盘收掉再展示内容。
        HubKeyboard::instance()->hide();
        updateKeyboardAvoidance();
        ui->titleEdit->setText(title + " [只读]");
        ui->titleEdit->setReadOnly(true);
        ui->contentEdit->setPlainText(content);
        ui->contentEdit->setReadOnly(true);
    }
    ui->titleEdit->show();
    ui->divider->show();
    ui->contentEdit->show();

    // Qt::TextInteractionFlags flags = ui->contentEdit->textInteractionFlags();
    // flags &= ~Qt::TextSelectableByMouse;
    // ui->contentEdit->setTextInteractionFlags(flags);
}

void Note::onTitleEditingFinished()
{
    if (!m_currentWritable || m_currentFilePath.isEmpty()) return;

    QString newTitle = ui->titleEdit->text().trimmed();
    if (newTitle.isEmpty() || newTitle == m_currentTitle) {
        ui->titleEdit->setText(m_currentTitle);
        return;
    }

    static const QRegularExpression invalidCharsRe(R"([\\/:*?"<>|])");
    newTitle.remove(QRegularExpression(invalidCharsRe));
    if (newTitle.isEmpty() || newTitle == m_currentTitle) {
        ui->titleEdit->setText(m_currentTitle);
        return;
    }

    QFileInfo oldFi(m_currentFilePath);
    const QString newPath = QString(NOTES_DIR) + "/" + newTitle;
    if (newPath == m_currentFilePath || QFile::exists(newPath)) {
        ui->titleEdit->setText(m_currentTitle);
        return;
    }

    saveCurrentNote();
    if (!QFile::rename(m_currentFilePath, newPath)) {
        ui->titleEdit->setText(m_currentTitle);
        return;
    }

    const QString oldFileName = oldFi.fileName();
    m_currentTitle    = newTitle;
    m_currentFilePath = newPath;

    for (int i = 0; i < ui->noteList->count(); ++i) {
        QListWidgetItem *it = ui->noteList->item(i);
        if (it && it->data(Qt::UserRole).toString() == oldFileName) {
            it->setText(newTitle);
            it->setData(Qt::UserRole, newTitle);
            break;
        }
    }
    ui->titleEdit->setText(newTitle);
}

void Note::saveCurrentNote()
{
    if (m_currentFilePath.isEmpty()) return;
    if (!m_currentWritable) return;

    QFile f(m_currentFilePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "保存失败:" << f.errorString();
        return;
    }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << ui->contentEdit->toPlainText();
    f.close();
}

void Note::onNewNoteClicked()
{
    saveCurrentNote();
    const QString newName  = generateNewNoteName();
    const QString filePath = filePathForNote(newName);

    QFile f(filePath);
    if (!f.open(QIODevice::ReadWrite | QIODevice::Text)) {
        qWarning() << "创建失败:" << f.errorString();
        return;
    }
    f.close();

    auto *item = new QListWidgetItem(newName);
    item->setData(Qt::UserRole, newName);
    ui->noteList->addItem(item);
    ui->noteList->setCurrentItem(item);

    openNote(newName, filePath);

    // 【旧代码】新建笔记后直接 QGuiApplication::inputMethod()->show()
    // 【后果】只弹键盘不管焦点，可能焦点还在笔记列表上，
    //         键盘按出来的字进不了正文（no focus 的典型场景）。
    // 【现在】showFor(页面, 控件) 先把焦点落到正文，再弹键盘。
    ui->contentEdit->setFocus(Qt::MouseFocusReason);
    HubKeyboard::instance()->showFor(this, ui->contentEdit);
    updateKeyboardAvoidance();
}

QString Note::generateNewNoteName()
{
    const QString base = "新建笔记";
    QString name = base;
    int idx = 2;
    while (QFile::exists(filePathForNote(name))) {
        name = QString("%1%2").arg(base).arg(idx);
        ++idx;
    }
    return name;
}

QString Note::filePathForNote(const QString &title) const
{
    return QString(NOTES_DIR) + "/" + title;
}

bool Note::eventFilter(QObject *obj, QEvent *event)
{
    if (!ui || !event) return QDialog::eventFilter(obj, event);

    QWidget *editViewport = ui->contentEdit ? ui->contentEdit->viewport() : nullptr;

    if (ui->contentEdit && (obj == ui->contentEdit
                            || (editViewport && obj == editViewport))) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me && me->button() == Qt::LeftButton) {
                m_contentPressPos = me->pos();
                m_contentLastY = me->pos().y();
                m_contentScrolling = false;
                QTextCursor cur = ui->contentEdit->textCursor();
                if (cur.hasSelection()) {
                    cur.clearSelection();
                    ui->contentEdit->setTextCursor(cur);
                }
            }
        } else if (event->type() == QEvent::MouseMove) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me && (me->buttons() & Qt::LeftButton)) {
                if (!m_contentScrolling
                    && (me->pos() - m_contentPressPos).manhattanLength() > 8) {
                    m_contentScrolling = true;
                    m_contentLastY = me->pos().y();
                    // QTextCursor cur = ui->contentEdit->textCursor();
                    // if (cur.hasSelection()) {
                    //     cur.clearSelection();
                    //     ui->contentEdit->setTextCursor(cur);
                    // }
                }
                if (m_contentScrolling) {
                    const int dy = m_contentLastY - me->pos().y();
                    m_contentLastY = me->pos().y();
                    QScrollBar *vBar = ui->contentEdit->verticalScrollBar();
                    if (vBar && vBar->maximum() > vBar->minimum()) {
                        vBar->setValue(vBar->value() + dy);
                    }
                    return true;
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me && me->button() == Qt::LeftButton) {
                const bool wasScrolling = m_contentScrolling;
                m_contentScrolling = false;

                // QTextCursor cur = ui->contentEdit->textCursor();
                // if (cur.hasSelection()) {
                //     cur.clearSelection();
                //     ui->contentEdit->setTextCursor(cur);
                // }

                if (wasScrolling)
                    return true;

                // 【旧代码】这里只调 QGuiApplication::inputMethod()->show()
                // 【后果】弹键盘前没确认正文有没有焦点，滚动手势后
                //         （m_contentScrolling 刚归位）焦点往往还漂着，
                //         键盘弹了按不出字：no focus to send key click。
                // 【现在】showFor 会先落户焦点到正文再弹键盘。
                if (m_currentWritable) {
                    HubKeyboard::instance()->showFor(this, ui->contentEdit);
                    updateKeyboardAvoidance();
                }
            }
        }
        // else if (event->type() == QEvent::MouseButtonDblClick) {
        //     return true;
        // }
    }

    QWidget *listViewport = (ui->noteList && ui->noteList->viewport())
                                ? ui->noteList->viewport() : nullptr;
    if (listViewport && obj == listViewport) {
        if (event->type() == QEvent::MouseButtonPress) {
            auto *me = static_cast<QMouseEvent *>(event);
            if (me && me->button() == Qt::LeftButton) {
                m_pressedItem = ui->noteList->itemAt(me->position().toPoint());
                if (m_pressedItem) {
                    m_pressGlobalPos = me->globalPosition().toPoint();
                    if (m_longPressTimer) m_longPressTimer->start();
                }
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            if (m_longPressTimer && m_longPressTimer->isActive()) {
                m_longPressTimer->stop();
                m_pressedItem = nullptr;
            }
        }
    }

    if (ui->titleEdit && obj == ui->titleEdit) {
        // 【旧代码】标题框只处理了回车，点击标题不弹键盘
        //【后果】用户点标题想改名，键盘不出来，只能先点一下正文。
        if (event->type() == QEvent::FocusIn) {
            // 焦点刚落到标题框：延迟一拍（singleShot(0)）等焦点
            // 事件处理完再弹，避免在 FocusIn 事件中途改焦点丢事件
            if (m_currentWritable) {
                QTimer::singleShot(0, this, [this]() {
                    HubKeyboard::instance()->showFor(this, ui->titleEdit);
                    updateKeyboardAvoidance();
                });
            }
        } else if (event->type() == QEvent::MouseButtonRelease) {
            // 【旧代码】没有这个分支。【后果】键盘一旦被收起，而焦点
            // 还留在输入框里时，再点一下输入框不会发 FocusIn
            // （焦点本来就在那），键盘就永远弹不回来了。
            // 【现在】点击也作为“我要输入”的信号。
            if (m_currentWritable) {
                HubKeyboard::instance()->showFor(this, ui->titleEdit);
                updateKeyboardAvoidance();
            }
        } else if (event->type() == QEvent::KeyPress) {
            auto *ke = static_cast<QKeyEvent *>(event);
            if (ke && (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter)) {
                // 【旧代码】这里只 clearFocus() 就完事了。
                //【后果】焦点清了、输入法却还开着：下一次按键盘
                //         直接报 no focus to send key click。
                //【现在】清焦点和收键盘必须成对出现。
                QWidget *fw = QApplication::focusWidget();
                if (fw) fw->clearFocus();
                HubKeyboard::instance()->hide();
                updateKeyboardAvoidance();
                return true;
            }
        }
    }

    return QDialog::eventFilter(obj, event);
}

// ==================== 键盘避让：用布局 margin 压缩内容区 ====================

void Note::updateKeyboardAvoidance()
{
    // =================================================================
    // 键盘避让：键盘弹出时压缩内容区，收起时恢复。
    //
    // 【旧代码的两大病根】
    //  1. 不管是不是本页在用键盘，一收到输入法信号就改自己的边距：
    //     在日历页弹键盘，藏在后面的记事本页也会跟着改布局，
    //     甚至把自己的键盘副本 show 出来，两个页面互相打架。
    //  2. 键盘显示时强行 setFocus 给正文/标题：
    //     焦点被这里抽走，用户点的是哪个框就没人管了，
    //     点标题弹键盘却又被强制跳到正文，各种错乱。
    //
    // 【现在】
    //  1. 先判断“键盘是不是真显示在本页”（isShownFor）才动手；
    //  2. 只管布局和位置，不碰焦点——焦点归 showFor() 管。
    // =================================================================
    QInputMethod *im = QGuiApplication::inputMethod();
    if (!im || !ui) return;

    QLayout *lay = layout();

    // 只有“本页拥有键盘”才处理；其它页面用它时本页什么都不做。
    // 旧代码没有这道门，任何页面的键盘一动，本页就跟着抽搐。
    const bool ownsKeyboard = isVisible()
                              && HubKeyboard::instance()->isShownFor(this);

    if (!ownsKeyboard) {
        // 键盘可能正挂在别的页面上，那种情况千万别动它
        // （旧代码会无条件 hide，把别人正在用的键盘藏掉）。
        if (HubKeyboard::instance()->isAttachedTo(this) && m_keyboardWidget)
            m_keyboardWidget->hide();
        // 不是本页在用 → 恢复内容区尺寸后返回
        if (lay && m_hasOrigGeom)
            lay->setContentsMargins(m_origMargins);
        return;
    }

    // 第一次进入时保存原始 margins（只在真正属于本页的第一次保存，
    // 避免把被别的页面改过的边距当成“原始值”存下来）
    if (lay && !m_hasOrigGeom) {
        m_origGeom = geometry();
        m_origMinH = minimumHeight();
        m_origMaxH = maximumHeight();
        m_origMargins = lay->contentsMargins();
        m_hasOrigGeom = true;
    }

    // 键盘显示 → 布局底部让出键盘高度，键盘容器贴在页面底部。
    // 注意这里坚决不 setFocus：焦点只由“用户点谁”和 showFor() 决定。
    // 旧代码在这里抢焦点，是点标题却跳到正文、页面互相干扰的元凶。
    if (lay && m_hasOrigGeom) {
        QMargins m = m_origMargins;
        m.setBottom(m.bottom() + HubKeyboard::kHeight);
        lay->setContentsMargins(m);
    }

    if (m_keyboardWidget) {
        m_keyboardWidget->setGeometry(0, height() - HubKeyboard::kHeight,
                                      width(), HubKeyboard::kHeight);
        m_keyboardWidget->show();
        m_keyboardWidget->raise();
    }

    // 让光标保持在可见区
    if (ui->contentEdit) {
        QTimer::singleShot(20, ui->contentEdit, [this]() {
            ui->contentEdit->ensureCursorVisible();
        });
    }
}

void Note::hideEvent(QHideEvent *event)
{
    // 本页隐藏：恢复被键盘压小的内容区，
    // 同时把键盘从本页摘下来（收键盘、清焦点、解除父子关系）。
    // 【旧代码】只 hide 了一下键盘，没解除父子关系：
    //【后果】键盘还记着“上个页面是谁”，下个页面弹它时状态错乱。
    if (QLayout *lay = layout()) {
        if (m_hasOrigGeom) lay->setContentsMargins(m_origMargins);
    }
    HubKeyboard::instance()->detach(this);
    QDialog::hideEvent(event);
}