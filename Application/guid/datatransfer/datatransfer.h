#ifndef DATATRANSFER_H
#define DATATRANSFER_H

#include <QDialog>
#include <QStringList>
#include <QIcon>
#include <QList>
#include <QSet>
#include <QButtonGroup>

namespace Ui {
class DataTransfer;
}

class QListWidgetItem;

class DataTransfer : public QDialog
{
    Q_OBJECT

public:
    enum Mode {
        ExportMode = 0, // 本地 -> 外部存储
        ImportMode = 1, // 外部存储 -> 本地
        ModeCount  = 2
    };

    enum Category {
        CatAlbum    = 0,
        CatMusic    = 1,
        CatRecord   = 2,
        CatVideo    = 3,
        CatNote     = 4,
        CatDatabase = 5,
        CatCount    = 6
    };

    struct CachedEntry {
        QString fileName;
        QString absPath;
        QIcon   icon;
    };

    explicit DataTransfer(QWidget *parent = nullptr);
    ~DataTransfer() override;

    // 增量扫描所有目录到内存容器（仅在构造及外部打开界面时调用）
    void refresh();
    void refresh_local();
    void noMountedShow();
    // 扫描最大外部块设备并挂载到 /mnt/external，随后初始化本地与外部子目录（仅在外部打开界面时调用）
    bool mountAndInitExternalStorage();

private slots:
    void onModeChanged(int id);
    void onCategoryChanged(int id);
    void onItemClicked(QListWidgetItem *item);
    void onSelectAllClicked();
    void onActionClicked();
    void onDeleteClicked();

private:
    void initDirs();
    void scanBucketIncremental(Mode mode, Category cat);
    void renderCurrentBucket();
    void updateSelectionSummary();

    QString dirFor(Mode mode, Category cat) const;
    QString targetDirFor(Mode mode, Category cat) const;
    QString subDirName(Category cat) const;
    QStringList suffixFilterFor(Category cat) const;
    QIcon iconForCategory(Category cat) const;
    QString findVideoThumb(const QString &videoDir, const QString &videoPath) const;

    void startTransferWithProgress(const QStringList &srcFiles, const QString &dstDir);
    void deleteSelectedFiles(const QStringList &selectedFiles);
    QString findLargestPartition(const QRegularExpression &pattern) const;

private:
    Ui::DataTransfer *ui = nullptr;
    QButtonGroup *m_modeGroup     = nullptr;
    QButtonGroup *m_categoryGroup = nullptr;

    Mode     m_mode     = ExportMode;
    Category m_category = CatAlbum;

    // 内存缓存：2 种模式 × 6 种分类的文件条目与勾选集合
    QList<CachedEntry> m_cache[ModeCount][CatCount];
    QSet<QString>      m_checkedSet[ModeCount][CatCount];

};

#endif // DATATRANSFER_H