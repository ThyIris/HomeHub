// ==================== datatransfer.cpp ====================
#include "datatransfer.h"
#include "ui_datatransfer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QListWidgetItem>
#include <QScroller>
#include <QScrollerProperties>
#include <QProcess>
#include <QTimer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <functional>
#include <memory>
#include <utility>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTextStream>
#include <sys/mount.h>   // 若使用 ::mount() 系统调用
#include <cerrno>
#include <cstring>
#include <QTimer>

#include "../../common/hub.h"
// ==================== 基础目录与子目录宏 ====================

namespace {

// 直接通过块设备 ioctl 获取容量（单位：字节）；失败返回 0
quint64 readBlockDeviceBytes(const QString &devPath)
{
    const QByteArray encoded = QFile::encodeName(devPath);
    const int fd = ::open(encoded.constData(), O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        return 0;
    }

    quint64 bytes = 0;
    const int ret = ::ioctl(fd, BLKGETSIZE64, &bytes);
    ::close(fd);

    return (ret == 0) ? bytes : 0;
}

QString currentMountedDevice(const QString &mountPoint)
{
    const int fd = ::open("/proc/mounts", O_RDONLY);
    if (fd < 0) {
        return QString();
    }

    QByteArray buf;
    char tmp[1024];
    for (;;) {
        const ssize_t n = ::read(fd, tmp, sizeof(tmp));
        if (n > 0) {
            buf.append(tmp, static_cast<int>(n));
        } else if (n == 0) {
            break;
        } else {
            if (errno == EINTR) {
                continue;
            }
            ::close(fd);
            return QString();
        }
    }
    ::close(fd);

    const QList<QByteArray> lines = buf.split('\n');
    for (const QByteArray &line : lines) {
        const QList<QByteArray> parts = line.split(' ');
        // /proc/mounts 格式：<device> <mountpoint> <fstype> <options> ...
        QList<QByteArray> nonEmpty;
        for (const QByteArray &p : parts) {
            if (!p.isEmpty()) {
                nonEmpty.append(p);
            }
        }
        if (nonEmpty.size() >= 2 && QString::fromLocal8Bit(nonEmpty.at(1)) == mountPoint) {
            return QString::fromLocal8Bit(nonEmpty.at(0));
        }
    }
    return QString();
}

} // namespace

QString DataTransfer::findLargestPartition(const QRegularExpression &pattern) const
{
    QDir devDir(QStringLiteral("/dev"));
    const QStringList entries = devDir.entryList(QDir::System | QDir::Files, QDir::Name);

    QString bestDevPath;
    quint64 maxBytes = 0;

    for (const QString &name : entries) {
        if (!pattern.match(name).hasMatch()) {
            continue;
        }
        const QString fullPath = devDir.absoluteFilePath(name);
        const quint64 bytes = readBlockDeviceBytes(fullPath);
        if (bytes > maxBytes) {
            maxBytes = bytes;
            bestDevPath = fullPath;
        }
    }

    return bestDevPath;
}

bool DataTransfer::mountAndInitExternalStorage()
{
    const QString mountPoint = QStringLiteral(EXTERNAL_BASE_DIR);
    QDir().mkpath(mountPoint);

    // 1. 优先扫描 /dev/sdaX，找到容量最大的分区
    QString targetDev = findLargestPartition(QRegularExpression(QStringLiteral("^sda[0-9]+$")));

    // 2. 若没有 sdaX，再扫描 /dev/mmcblk0pX，找到容量最大的分区
    if (targetDev.isEmpty()) {
        targetDev = findLargestPartition(QRegularExpression(QStringLiteral("^mmcblk0p[0-9]+$")));
    }

    bool mounted = false;
    if (!targetDev.isEmpty()) {
        const QString existingDev = currentMountedDevice(mountPoint);
        // qDebug() << existingDev;
        if (!existingDev.isEmpty()) {
            QProcess::execute(QStringLiteral("umount"), {mountPoint});
        }
        mounted = (QProcess::execute(QStringLiteral("mount"), {targetDev, mountPoint}) == 0);
    }

    // 3. 初始化本地目录；仅在外部设备挂载成功时初始化外部存储子目录
    if(mounted)
        initDirs();

    return mounted;
}

DataTransfer::DataTransfer(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DataTransfer)
{
    ui->setupUi(this);

    bool mounted = mountAndInitExternalStorage();

    // 列表惯性滚动
    QScroller::grabGesture(ui->fileList->viewport(), QScroller::TouchGesture);
    QScroller::grabGesture(ui->fileList->viewport(), QScroller::LeftMouseButtonGesture);
    {
        QScroller *scroller = QScroller::scroller(ui->fileList->viewport());
        QScrollerProperties props = scroller->scrollerProperties();
        props.setScrollMetric(QScrollerProperties::MousePressEventDelay, 0.05);
        props.setScrollMetric(QScrollerProperties::DragStartDistance, 0.005);
        scroller->setScrollerProperties(props);
    }

    // 返回按钮
    connect(ui->backButton, &QPushButton::clicked, this, [this, parent]() {
        const QString mountPoint = QStringLiteral(EXTERNAL_BASE_DIR);
        QProcess::execute(QStringLiteral("umount"), {mountPoint});
        if (parent) parent->show();
        hide();
    });

    // 左侧模式互斥组（导出 / 导入）
    m_modeGroup = new QButtonGroup(this);
    m_modeGroup->setExclusive(true);
    m_modeGroup->addButton(ui->exportTabBtn, ExportMode);
    m_modeGroup->addButton(ui->importTabBtn, ImportMode);
    connect(m_modeGroup, &QButtonGroup::idClicked,
            this, &DataTransfer::onModeChanged);

    // 右侧顶部分类互斥组（相册 / 音乐 / 录音 / 视频 / 笔记 / 数据库）
    m_categoryGroup = new QButtonGroup(this);
    m_categoryGroup->setExclusive(true);
    m_categoryGroup->addButton(ui->catAlbumBtn,  CatAlbum);
    m_categoryGroup->addButton(ui->catMusicBtn,  CatMusic);
    m_categoryGroup->addButton(ui->catRecordBtn, CatRecord);
    m_categoryGroup->addButton(ui->catVideoBtn,  CatVideo);
    m_categoryGroup->addButton(ui->catNoteBtn,   CatNote);
    m_categoryGroup->addButton(ui->catDbBtn,     CatDatabase);
    connect(m_categoryGroup, &QButtonGroup::idClicked,
            this, &DataTransfer::onCategoryChanged);

    // 列表项点击多选
    connect(ui->fileList, &QListWidget::itemClicked,
            this, &DataTransfer::onItemClicked);

    // 全选 / 取消全选 & 执行导入/导出
    connect(ui->selectAllBtn, &QPushButton::clicked,
            this, &DataTransfer::onSelectAllClicked);
    connect(ui->actionBtn, &QPushButton::clicked,
            this, &DataTransfer::onActionClicked);
    connect(ui->deleteBtn, &QPushButton::clicked,
            this, &DataTransfer::onDeleteClicked);

    // 默认选中：导出 + 相册
    ui->exportTabBtn->setChecked(true);
    ui->catAlbumBtn->setChecked(true);
    ui->pageTitleLabel->setText(QStringLiteral("数据导出"));
    ui->actionBtn->setText(QStringLiteral("导出"));

    // 构造函数中增量扫描一次缓存并渲染当前页
    if(mounted){
        refresh();
    }
    else
        refresh_local();
}

DataTransfer::~DataTransfer()
{
    delete ui;
}

void DataTransfer::initDirs()
{
    for (int c = 0; c < CatCount; ++c) {
        const QString sub = subDirName(static_cast<Category>(c));
        QDir().mkpath(QStringLiteral(LOCAL_BASE_DIR) + "/" + sub);
        QDir().mkpath(QStringLiteral(EXTERNAL_BASE_DIR) + "/" + sub);
    }

    QDir().mkpath(QStringLiteral(LOCAL_BASE_DIR) + "/" + QStringLiteral(SUBDIR_VIDEO)
                  + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR));
    QDir().mkpath(QStringLiteral(EXTERNAL_BASE_DIR) + "/" + QStringLiteral(SUBDIR_VIDEO)
                  + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR));
}

QString DataTransfer::subDirName(Category cat) const
{
    switch (cat) {
    case CatAlbum:    return QStringLiteral(SUBDIR_ALBUM);
    case CatMusic:    return QStringLiteral(SUBDIR_MUSIC);
    case CatRecord:   return QStringLiteral(SUBDIR_RECORD);
    case CatVideo:    return QStringLiteral(SUBDIR_VIDEO);
    case CatNote:     return QStringLiteral(SUBDIR_NOTE);
    case CatDatabase: return QStringLiteral(SUBDIR_DB);
    default:          return QString();
    }
}

QString DataTransfer::dirFor(Mode mode, Category cat) const
{
    const QString base = (mode == ExportMode)
    ? QStringLiteral(LOCAL_BASE_DIR)
    : QStringLiteral(EXTERNAL_BASE_DIR);
    return base + "/" + subDirName(cat);
}

QString DataTransfer::targetDirFor(Mode mode, Category cat) const
{
    const QString base = (mode == ExportMode)
    ? QStringLiteral(EXTERNAL_BASE_DIR)
    : QStringLiteral(LOCAL_BASE_DIR);
    return base + "/" + subDirName(cat);
}

QStringList DataTransfer::suffixFilterFor(Category cat) const
{
    switch (cat) {
    case CatAlbum:
        return {"jpg", "jpeg", "png", "bmp", "gif", "webp", "tif", "tiff"};
    case CatMusic:
        return {"mp3", "wav", "flac", "ogg", "m4a", "aac", "wma", "ape"};
    case CatRecord:
        return {"wav", "mp3", "m4a", "aac", "amr", "ogg", "flac"};
    case CatVideo:
        return {"mp4", "mkv", "avi", "mov", "webm", "flv", "wmv", "m4v", "3gp", "ts"};
    case CatNote:
        return {"txt"}; // 无后缀文件在 scanBucketIncremental 中单独放行
    case CatDatabase:
        return {"db", "sqlite", "sqlite3", "sql", "json"};
    default:
        return {};
    }
}

QIcon DataTransfer::iconForCategory(Category cat) const
{
    switch (cat) {
    case CatMusic:
        return QIcon(QStringLiteral(":/pics/Icons/pics/Icons/tomplay-sheet-music-256.png"));
    case CatRecord:
        return QIcon(QStringLiteral(":/pics/Icons/pics/Icons/musicana-organizer-player-256.png"));
    case CatVideo:
        return QIcon(QStringLiteral(":/pics/Icons/pics/Icons/novavideo-video-editor-maker-256.png"));
    case CatAlbum:
    case CatNote:
    case CatDatabase:
    default:
        return style()->standardIcon(QStyle::SP_FileIcon);
    }
}

QString DataTransfer::findVideoThumb(const QString &videoDir, const QString &videoPath) const
{
    static const QStringList kThumbSuffixes = {
        "jpg", "jpeg", "png", "bmp", "webp"
    };

    const QString baseName = QFileInfo(videoPath).completeBaseName();
    QDir thumbDir(videoDir + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR));
    if (!thumbDir.exists()) return QString();

    for (const QString &suf : kThumbSuffixes) {
        const QString candidate = thumbDir.absoluteFilePath(baseName + "." + suf);
        if (QFile::exists(candidate)) return candidate;
    }
    return QString();
}

// ---------------- 增量扫描 2×6 全部桶到内存缓存 ----------------
void DataTransfer::refresh()
{
    for (int m = 0; m < ModeCount; ++m) {
        for (int c = 0; c < CatCount; ++c) {
            scanBucketIncremental(static_cast<Mode>(m), static_cast<Category>(c));
        }
    }
    renderCurrentBucket();
}

void DataTransfer::refresh_local()
{
    for (int c = 0; c < CatCount; ++c) {
        scanBucketIncremental(ExportMode, static_cast<Category>(c));
    }
    renderCurrentBucket();
}

void DataTransfer::scanBucketIncremental(Mode mode, Category cat)
{
    auto &entries    = m_cache[mode][cat];
    auto &checkedSet = m_checkedSet[mode][cat];

    const QString srcPath = dirFor(mode, cat);
    QDir dir(srcPath);
    if (!dir.exists()) {
        entries.clear();
        checkedSet.clear();
        QDir().mkpath(srcPath);
        return;
    }

    const QFileInfoList files = dir.entryInfoList(
        QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
    const QStringList validSuffixes = suffixFilterFor(cat);

    // 1. 收集当前磁盘上的有效路径集合
    QSet<QString> diskPaths;
    for (const QFileInfo &fi : std::as_const(files)) {
        const QString suf = fi.suffix().toLower();
        const bool ok = (cat == CatNote)
                            ? (suf.isEmpty() || validSuffixes.contains(suf))
                            : validSuffixes.contains(suf);
        if (!ok) continue;
        diskPaths.insert(fi.absoluteFilePath());
    }

    // 2. 移除磁盘上已不存在的缓存条目，并清理无效勾选
    for (int i = entries.count() - 1; i >= 0; --i) {
        if (!diskPaths.contains(entries.at(i).absPath)) {
            checkedSet.remove(entries.at(i).absPath);
            entries.removeAt(i);
        }
    }

    // 3. 记录仍在缓存中的路径，避免重复生成图标
    QSet<QString> existingPaths;
    for (const CachedEntry &e : std::as_const(entries)) {
        existingPaths.insert(e.absPath);
    }

    // 4. 增量添加新文件到缓存容器
    const QIcon fallbackIcon = iconForCategory(cat);
    for (const QFileInfo &fi : std::as_const(files)) {
        const QString suf = fi.suffix().toLower();
        const bool ok = (cat == CatNote)
                            ? (suf.isEmpty() || validSuffixes.contains(suf))
                            : validSuffixes.contains(suf);
        if (!ok) continue;

        const QString absPath = fi.absoluteFilePath();
        if (existingPaths.contains(absPath)) continue;

        QIcon itemIcon;
        if (cat == CatAlbum) {
            itemIcon = QIcon(absPath);
        } else if (cat == CatVideo) {
            const QString thumb = findVideoThumb(srcPath, absPath);
            itemIcon = thumb.isEmpty() ? fallbackIcon : QIcon(thumb);
        } else {
            itemIcon = fallbackIcon;
        }
        if (itemIcon.isNull()) itemIcon = fallbackIcon;

        entries.append(CachedEntry{fi.fileName(), absPath, itemIcon});
    }
}

// ---------------- 直接从缓存容器渲染当前选中的模式 + 分类（不扫磁盘） ----------------
void DataTransfer::renderCurrentBucket()
{
    const bool isExport = (m_mode == ExportMode);
    const QString srcPath = dirFor(m_mode, m_category);
    ui->pathHintLabel->setText(
        (isExport ? QStringLiteral("源目录(本地)：") : QStringLiteral("源目录(外部)："))
        + QDir(srcPath).absolutePath());

    ui->fileList->clear();

    const auto &entries    = m_cache[m_mode][m_category];
    const auto &checkedSet = m_checkedSet[m_mode][m_category];

    for (const CachedEntry &e : entries) {
        auto *item = new QListWidgetItem(e.icon, e.fileName);
        item->setData(Qt::UserRole, e.absPath);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);

        const bool isChecked = checkedSet.contains(e.absPath);
        item->setCheckState(isChecked ? Qt::Checked : Qt::Unchecked);
        ui->fileList->addItem(item);
        item->setSelected(isChecked);
    }

    updateSelectionSummary();
}

void DataTransfer::onModeChanged(int id)
{
    m_mode = static_cast<Mode>(id);
    const bool isExport = (m_mode == ExportMode);
    ui->pageTitleLabel->setText(isExport ? QStringLiteral("数据导出")
                                         : QStringLiteral("数据导入"));
    ui->actionBtn->setText(isExport ? QStringLiteral("导出")
                                    : QStringLiteral("导入"));

    // 直接从内存容器切换显示，不扫描磁盘
    renderCurrentBucket();
}

void DataTransfer::onCategoryChanged(int id)
{
    m_category = static_cast<Category>(id);

    // 直接从内存容器切换显示，不扫描磁盘
    renderCurrentBucket();
}

void DataTransfer::onItemClicked(QListWidgetItem *item)
{
    if (!item) return;

    const bool willCheck = (item->checkState() != Qt::Checked);
    item->setCheckState(willCheck ? Qt::Checked : Qt::Unchecked);
    item->setSelected(willCheck);

    const QString absPath = item->data(Qt::UserRole).toString();
    auto &checkedSet = m_checkedSet[m_mode][m_category];
    if (willCheck) {
        checkedSet.insert(absPath);
    } else {
        checkedSet.remove(absPath);
    }

    updateSelectionSummary();
}

void DataTransfer::onSelectAllClicked()
{
    const int total = ui->fileList->count();
    if (total == 0) return;

    auto &checkedSet = m_checkedSet[m_mode][m_category];
    const bool selectAll = (checkedSet.count() < total);

    checkedSet.clear();
    for (int i = 0; i < total; ++i) {
        QListWidgetItem *it = ui->fileList->item(i);
        it->setCheckState(selectAll ? Qt::Checked : Qt::Unchecked);
        it->setSelected(selectAll);
        if (selectAll) {
            checkedSet.insert(it->data(Qt::UserRole).toString());
        }
    }

    updateSelectionSummary();
}

void DataTransfer::updateSelectionSummary()
{
    const int total = ui->fileList->count();
    const int sel   = m_checkedSet[m_mode][m_category].count();
    const bool isExport = (m_mode == ExportMode);

    ui->countLabel->setText(QStringLiteral("已选 %1 / %2 项").arg(sel).arg(total));
    ui->selectAllBtn->setText((total > 0 && sel == total)
                                  ? QStringLiteral("取消全选")
                                  : QStringLiteral("全选"));
    ui->actionBtn->setEnabled(sel > 0);

    ui->deleteBtn->setVisible(isExport);
    ui->deleteBtn->setEnabled(isExport && sel > 0);
}

void DataTransfer::onActionClicked()
{
    // 按列表展示顺序收集已勾选项
    QStringList selectedFiles;
    const auto &entries    = m_cache[m_mode][m_category];
    const auto &checkedSet = m_checkedSet[m_mode][m_category];
    for (const CachedEntry &e : entries) {
        if (checkedSet.contains(e.absPath)) {
            selectedFiles.append(e.absPath);
        }
    }
    if (selectedFiles.isEmpty()) return;

    const QString srcDir = dirFor(m_mode, m_category);
    const QString dstDir = targetDirFor(m_mode, m_category);
    QDir().mkpath(dstDir);

    QStringList tasks = selectedFiles;

    if (m_category == CatVideo) {
        const QString dstThumbDir = dstDir + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR);
        QDir().mkpath(dstThumbDir);

        for (const QString &vPath : std::as_const(selectedFiles)) {
            const QString thumb = findVideoThumb(srcDir, vPath);
            if (!thumb.isEmpty() && !tasks.contains(thumb)) {
                tasks.append(thumb);
            }
        }
    }

    startTransferWithProgress(tasks, dstDir);
}

void DataTransfer::onDeleteClicked()
{
    if (m_mode != ExportMode) return;

    QStringList selectedFiles;
    const auto &entries    = m_cache[m_mode][m_category];
    const auto &checkedSet = m_checkedSet[m_mode][m_category];
    for (const CachedEntry &e : entries) {
        if (checkedSet.contains(e.absPath)) {
            selectedFiles.append(e.absPath);
        }
    }
    if (selectedFiles.isEmpty()) return;

    QMessageBox msgBox(this);
    msgBox.setWindowTitle(QStringLiteral("删除选中文件"));
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setText(QStringLiteral("是否删除选中的 %1 个文件？").arg(selectedFiles.count()));
    msgBox.setStyleSheet(R"(
        QMessageBox {
            background-color: #FFFFFF;
            border-radius: 14px;
            min-width: 300px;
        }
        QMessageBox QLabel {
            color: #1E2A38;
            font-size: 16px;
            font-weight: bold;
            background: transparent;
            padding: 6px 4px;
        }
        QPushButton {
            min-width: 80px;
            min-height: 36px;
            max-width: 80px;
            min-height: 36px;
            border: none;
            border-radius: 10px;
            padding: 6px 18px;
            font-size: 15px;
            font-weight: bold;
        }
        QPushButton[text="取消"] {
            background-color: rgb(220, 220, 220);
            color: #1E2A38;
        }
        QPushButton[text="取消"]:hover {
            background-color: rgb(200, 200, 200);
        }
        QPushButton[text="确定"] {
            background-color: rgb(48, 48, 48);
            color: #FFFFFF;
        }
        QPushButton[text="确定"]:hover {
            background-color: rgb(64, 64, 64);
        }
        QPushButton[text="确定"]:pressed {
            background-color: rgb(80, 80, 80);
        }
    )");
    QPushButton *confirmBtn = msgBox.addButton(QStringLiteral("确定"), QMessageBox::AcceptRole);
    QPushButton *cancelBtn  = msgBox.addButton(QStringLiteral("取消"), QMessageBox::RejectRole);
    msgBox.setDefaultButton(cancelBtn);

    msgBox.exec();
    if (msgBox.clickedButton() != confirmBtn) {
        return;
    }

    deleteSelectedFiles(selectedFiles);
}

void DataTransfer::deleteSelectedFiles(const QStringList &selectedFiles)
{
    const QString srcDir = dirFor(m_mode, m_category);
    auto &entries    = m_cache[m_mode][m_category];
    auto &checkedSet = m_checkedSet[m_mode][m_category];

    QSet<QString> removedPaths;
    int failCnt = 0;

    for (const QString &filePath : selectedFiles) {
        if (QFile::remove(filePath)) {
            removedPaths.insert(filePath);
            checkedSet.remove(filePath);

            if (m_category == CatVideo) {
                const QString thumbPath = findVideoThumb(srcDir, filePath);
                if (!thumbPath.isEmpty() && QFile::exists(thumbPath)) {
                    QFile::remove(thumbPath);
                }
            }
        } else {
            ++failCnt;
        }
    }

    for (int i = entries.count() - 1; i >= 0; --i) {
        if (removedPaths.contains(entries.at(i).absPath)) {
            entries.removeAt(i);
        }
    }

    renderCurrentBucket();

    if (failCnt > 0) {
        QMessageBox::warning(
            this,
            QStringLiteral("删除提示"),
            QStringLiteral("有 %1 个文件删除失败，请检查文件占用或权限。").arg(failCnt));
    }
}

// ==================== 弹出进度条窗口并逐个执行拷贝命令 ====================
void DataTransfer::startTransferWithProgress(const QStringList &srcFiles, const QString &dstDir)
{
    const QString opTitle = (m_mode == ExportMode)
    ? QStringLiteral("正在导出文件")
    : QStringLiteral("正在导入文件");
    const QString srcThumbDir = QDir(dirFor(m_mode, CatVideo) + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR))
                                    .absolutePath();
    const QString dstThumbDir = QDir(dstDir + "/" + QStringLiteral(VIDEO_THUMB_SUBDIR))
                                    .absolutePath();

    auto *progDlg = new QDialog(this);
    progDlg->setWindowTitle(opTitle);
    progDlg->setFixedSize(300, 140);
    progDlg->setWindowModality(Qt::ApplicationModal);
    progDlg->setStyleSheet(R"(
        QDialog {
            background-color: #FFFFFF;
            border-radius: 14px;
        }
        QLabel#titleLbl {
            font-size: 16px;
            font-weight: bold;
            color: #1E2A38;
        }
        QLabel#fileLbl {
            font-size: 12px;
            color: #667085;
        }
        QProgressBar {
            border: none;
            border-radius: 3px;
            background-color: #FFFFFF;
            min-height: 6px;
            max-height: 6px;
        }
        QProgressBar::chunk {
            background-color: #6B6B6B;
            border-radius: 4px;
        }
        QPushButton#cancelBtn,
        QPushButton#doneBtn {
            background-color: rgb(48, 48, 48);
            color: #FFFFFF;
            border: none;
            border-radius: 8px;
            padding: 6px 20px;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton#cancelBtn:hover,
        QPushButton#doneBtn:hover {
            background-color: rgb(64, 64, 64);
            color: #FFFFFF;
        }
    )");

    auto *layout   = new QVBoxLayout(progDlg);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(10);

    auto *titleLbl = new QLabel(opTitle, progDlg);
    titleLbl->setObjectName("titleLbl");

    auto *fileLbl  = new QLabel(QStringLiteral("准备开始..."), progDlg);
    fileLbl->setObjectName("fileLbl");

    auto *bar      = new QProgressBar(progDlg);
    bar->setRange(0, srcFiles.count());
    bar->setValue(0);
    bar->setTextVisible(false);

    auto *btnRow   = new QHBoxLayout();
    btnRow->addStretch();
    auto *actionBtn = new QPushButton(QStringLiteral("取消"), progDlg);
    actionBtn->setObjectName("cancelBtn");
    btnRow->addWidget(actionBtn);

    layout->addWidget(titleLbl);
    layout->addWidget(fileLbl);
    layout->addWidget(bar);
    layout->addLayout(btnRow);

    progDlg->move(this->geometry().center() - QPoint(progDlg->width() / 2, progDlg->height() / 2));

    // std::make_shared<> 指针类型，在lambda函数捕获后可以对其值进行修改
    auto canceled = std::make_shared<bool>(false);
    auto index    = std::make_shared<int>(0);
    auto failCnt  = std::make_shared<int>(0);

    connect(actionBtn, &QPushButton::clicked, progDlg, [canceled, actionBtn, fileLbl]() {
        *canceled = true;
        actionBtn->setEnabled(false);
        fileLbl->setText(QStringLiteral("正在取消..."));
    });

    auto copyNext = std::make_shared<std::function<void()>>();
    *copyNext = [this, progDlg, bar, fileLbl, actionBtn, srcFiles, dstDir,
                 srcThumbDir, dstThumbDir, canceled, index, failCnt, copyNext]() {
        if (*canceled || *index >= srcFiles.count()) {
            bar->setValue(*index);
            if (*canceled) {
                fileLbl->setText(QStringLiteral("已取消（已完成 %1 / %2）")
                                     .arg(*index).arg(srcFiles.count()));
            } else if (*failCnt > 0) {
                fileLbl->setText(QStringLiteral("完成，其中 %1 个文件复制失败").arg(*failCnt));
            } else {
                fileLbl->setText(QStringLiteral("全部完成（共 %1 个文件）").arg(srcFiles.count()));
            }
            actionBtn->setText(QStringLiteral("完成"));
            actionBtn->setObjectName("doneBtn");
            actionBtn->style()->unpolish(actionBtn);
            actionBtn->style()->polish(actionBtn);
            actionBtn->setEnabled(true);
            disconnect(actionBtn, nullptr, progDlg, nullptr);
            connect(actionBtn, &QPushButton::clicked, progDlg, &QDialog::accept);
            return;
        }

        const QString srcFile = srcFiles.at(*index);
        const QFileInfo fi(srcFile);
        const bool isVideoThumb = (m_category == CatVideo)
                                  && (QDir(fi.absolutePath()).absolutePath() == srcThumbDir);
        const QString baseTargetDir = isVideoThumb ? dstThumbDir : dstDir;

        // 重名自动补 (1)、(2)... 不硬覆盖
        QString dstFile = QDir(baseTargetDir).absoluteFilePath(fi.fileName());
        if (QFile::exists(dstFile)) {
            const QString baseName = fi.completeBaseName();
            const QString suffix   = fi.suffix();
            int seq = 2;
            do {
                const QString candidateName = suffix.isEmpty()
                ? QStringLiteral("%1(%2)").arg(baseName).arg(seq)
                : QStringLiteral("%1(%2).%3").arg(baseName).arg(seq).arg(suffix);
                dstFile = QDir(baseTargetDir).absoluteFilePath(candidateName);
                ++seq;
            } while (QFile::exists(dstFile));
        }

        fileLbl->setText(QStringLiteral("(%1/%2) %3")
                             .arg(*index + 1)
                             .arg(srcFiles.count())
                             .arg(isVideoThumb
                                      ? (QStringLiteral("封面/") + fi.fileName())
                                      : fi.fileName()));

        auto *proc = new QProcess(progDlg);
        connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                progDlg, [proc, bar, index, failCnt, copyNext, progDlg](int exitCode, QProcess::ExitStatus status) {
                    proc->deleteLater();
                    if (status != QProcess::NormalExit || exitCode != 0) {
                        ++(*failCnt);
                    }
                    ++(*index);
                    bar->setValue(*index);
                    QTimer::singleShot(5, progDlg, *copyNext);
                });

#ifdef Q_OS_WIN
        const QString winSrc = QDir::toNativeSeparators(fi.absoluteFilePath());
        const QString winDst = QDir::toNativeSeparators(dstFile);
        proc->start(QStringLiteral("cmd.exe"),
                    {QStringLiteral("/c"), QStringLiteral("copy"),
                     QStringLiteral("/Y"), winSrc, winDst});
#else
        proc->start(QStringLiteral("cp"),
                    {QStringLiteral("-f"), fi.absoluteFilePath(), dstFile});
#endif
    };

    QTimer::singleShot(0, progDlg, *copyNext);
    progDlg->exec();
    progDlg->deleteLater();
}

void DataTransfer::noMountedShow(){
    QMessageBox msgBox(this);
    msgBox.setWindowTitle(QStringLiteral("外部存储提示"));
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setText(QStringLiteral("未检测到可用外部存储设备（/dev/sdaX 或 /dev/mmcblk0pX），或未成功挂载"));
    msgBox.setStyleSheet(R"(
        QMessageBox {
            background-color: #FFFFFF;
            border-radius: 14px;
            min-width: 300px;
        }
        QMessageBox QLabel {
            color: #1E2A38;
            font-size: 16px;
            font-weight: bold;
            background: transparent;
            padding: 6px 4px;
        }
        QPushButton {
            min-width: 80px;
            min-height: 36px;
            max-width: 80px;
            border: none;
            border-radius: 10px;
            padding: 6px 18px;
            font-size: 15px;
            font-weight: bold;
            background-color: rgb(48, 48, 48);
            color: #FFFFFF;
        }
        QPushButton:hover {
            background-color: rgb(64, 64, 64);
        }
        QPushButton:pressed {
            background-color: rgb(80, 80, 80);
        }
    )");
    QPushButton *okBtn = msgBox.addButton(QStringLiteral("确定"), QMessageBox::AcceptRole);
    msgBox.setDefaultButton(okBtn);
    msgBox.exec();

    QTimer::singleShot(0, this, [this]() {
        if (parentWidget()) parentWidget()->show();
        hide();
    });
}