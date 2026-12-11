#ifndef NOTE_H
#define NOTE_H

#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QStringConverter>
#include <QTimer>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QCursor>
#include <QGuiApplication>
#include <QInputMethod>
#include <QDebug>
#include <QRegularExpression>
#include <QScrollBar>
#include <QPointer>

class QQuickWidget;
class QListWidgetItem;   // ★ 关键：补回这一行

namespace Ui {
class Note;
}

class Note : public QDialog
{
    Q_OBJECT

public:
    explicit Note(QWidget *parent = nullptr);
    void initFileSystem();
    void hideEditArea();
    void loadNoteFiles();
    void setupVirtualKeyboard();
    ~Note();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onNoteItemClicked(QListWidgetItem *item);
    void onNewNoteClicked();
    void onTitleEditingFinished();

private:
    void openNote(const QString &title, const QString &filePath);
    void saveCurrentNote();
    void updateKeyboardAvoidance();
    QString generateNewNoteName();
    QString filePathForNote(const QString &title) const;

    Ui::Note *ui;

    QString m_currentTitle;
    QString m_currentFilePath;
    bool    m_currentWritable = false;

    QTimer          *m_longPressTimer = nullptr;
    QListWidgetItem *m_pressedItem    = nullptr;
    QMenu           *m_deleteMenu     = nullptr;
    QAction         *m_deleteAction   = nullptr;
    QPoint m_pressGlobalPos;
    QPoint m_contentPressPos;
    int m_contentLastY = 0;
    bool m_contentScrolling = false;

    QRect m_origGeom;
    bool m_hasOrigGeom = false;
    int m_origMinH = 0;
    int m_origMaxH = QWIDGETSIZE_MAX;

    QPointer<QQuickWidget> m_keyboardWidget;
    QMargins m_origMargins;
};

#endif // NOTE_H