#include "hub.h"
#include "hub_log.h"
#include "jsonrpc.h"
#include "cJSON.h"

#define EPOLL_NUM       1

static volatile sig_atomic_t g_quit;
static sqlite3 *db = NULL;
static int otaagent_socket_fd = -1;

static void QuitSignal_Handler(int sig){
    g_quit = 1;
}

static ssize_t write_all(int fd, const void *buf, size_t count)
{
    const char *p = (const char *)buf;
    size_t left = count;

    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        p += (size_t)n;
        left -= (size_t)n;
    }
    return (ssize_t)count;
}

static int ensure_dir_exists(const char *dir)
{
    struct stat st;
    if (stat(dir, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return 0;
        }
        HubLog(HUB_LOG_ERROR, "OTA: path exists but is not a directory", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: path exists but is not a directory", false, NULL);
        return -1;
    }
    if (mkdir(dir, 0755) != 0 && errno != EEXIST) {
        perror("OTA: mkdir failed");
        HubLog(HUB_LOG_ERROR, "OTA: mkdir failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: mkdir failed", false, NULL);
        return -1;
    }
    return 0;
}

static char *read_file_to_buf(const char *path)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return NULL;
    }

    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 0) {
        close(fd);
        return NULL;
    }

    size_t len = (size_t)st.st_size;
    char *buf = (char *)malloc(len + 1);
    if (!buf) {
        close(fd);
        return NULL;
    }

    size_t total = 0;
    while (total < len) {
        ssize_t n = read(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            free(buf);
            close(fd);
            return NULL;
        }
        if (n == 0) {
            break;
        }
        total += (size_t)n;
    }

    buf[total] = '\0';
    close(fd);
    return buf;
}

static int create_default_local_version(const char *path)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return -1;
    }
    cJSON_AddStringToObject(root, OTA_PACKET_JSON_VERSION, "v0.0.0");
    cJSON_AddStringToObject(root, OTA_PACKET_JSON_BUILD_TIME, "1970-01-01 00:00:00");

    char *json_str = cJSON_Print(root);
    cJSON_Delete(root);
    if (!json_str) {
        return -1;
    }

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("OTA: open local_version.json failed");
        HubLog(HUB_LOG_ERROR, "OTA: open local_version.json failed", true, db);
        free(json_str);
        return -1;
    }

    size_t len = strlen(json_str);
    if (write_all(fd, json_str, len) != (ssize_t)len) {
        perror("OTA: write local_version.json failed");
        HubLog(HUB_LOG_ERROR, "OTA: write local_version.json failed", true, db);
        close(fd);
        free(json_str);
        return -1;
    }

    fsync(fd);
    close(fd);
    free(json_str);
    return 0;
}

/* 比较三段式版本号（支持前导 v/V）：a > b 返回 1，a < b 返回 -1，相等返回 0 */
static int compare_semver(const char *a, const char *b)
{
    int a_maj = 0, a_min = 0, a_pat = 0;
    int b_maj = 0, b_min = 0, b_pat = 0;

    if (a && (a[0] == 'v' || a[0] == 'V')) a++;
    if (b && (b[0] == 'v' || b[0] == 'V')) b++;

    if (a) sscanf(a, "%d.%d.%d", &a_maj, &a_min, &a_pat);
    if (b) sscanf(b, "%d.%d.%d", &b_maj, &b_min, &b_pat);

    if (a_maj != b_maj) return (a_maj > b_maj) ? 1 : -1;
    if (a_min != b_min) return (a_min > b_min) ? 1 : -1;
    if (a_pat != b_pat) return (a_pat > b_pat) ? 1 : -1;
    return 0;
}

/* 比较 "YYYY-MM-DD HH:MM:SS" 时间字符串：a > b 返回 1，a < b 返回 -1，相等返回 0 */
static int compare_build_time(const char *a, const char *b)
{
    int cmp = strcmp(a ? a : "", b ? b : "");
    if (cmp > 0) return 1;
    if (cmp < 0) return -1;
    return 0;
}

static int calc_sha256_hex(const char *file_path, char *out_hex, size_t out_sz)
{
    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(cmd, sizeof(cmd), "sha256sum '%s' 2>/dev/null", file_path);

    // popen 会连接到内部 fork 出的执行 cmd 命令的子进程的 stdout，用 fp 即可读取 sha256sum 的输出结果
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        perror("OTA: popen sha256sum failed");
        return -1;
    }

    char line[CJSON_MEMBER_BUF_LEN] = {0};
    if (!fgets(line, sizeof(line), fp)) {
        pclose(fp);
        return -1;
    }
    int status = pclose(fp);
    if (status != 0) {
        return -1;
    }

    char *space = strchr(line, ' ');
    if (space) {
        *space = '\0';
    }
    // strcspn 返回 str1 中连续不出现存在于 str2 列表中的字符的个数
    line[strcspn(line, "\r\n")] = '\0';

    if (strlen(line) != 64 || strlen(line) >= out_sz) {
        return -1;
    }

    for (size_t i = 0; i < 64; i++) {
        if (line[i] >= 'A' && line[i] <= 'F') {
            line[i] = (char)(line[i] - 'A' + 'a');
        }
    }
    strcpy(out_hex, line);
    return 0;
}

static int save_local_version(const char *path, const char *version, const char *build_time)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return -1;
    }
    cJSON_AddStringToObject(root, "version", version);
    cJSON_AddStringToObject(root, "build_time", build_time);

    char *json_str = cJSON_Print(root);
    cJSON_Delete(root);
    if (!json_str) {
        return -1;
    }

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        perror("OTA: open local_version.json for update failed");
        HubLog(HUB_LOG_ERROR, "OTA: open local_version.json for update failed", true, db);
        free(json_str);
        return -1;
    }

    size_t len = strlen(json_str);
    if (write_all(fd, json_str, len) != (ssize_t)len) {
        perror("OTA: write updated local_version.json failed");
        HubLog(HUB_LOG_ERROR, "OTA: write updated local_version.json failed", true, db);
        close(fd);
        free(json_str);
        return -1;
    }

    fsync(fd);
    close(fd);
    free(json_str);
    return 0;
}

/* [新增] 递归删除目录内所有文件和子目录，保留 dir 本身 */
static void remove_dir_contents(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) {
        return;
    }

    struct dirent *ent;
    char path[CJSON_MEMBER_BUF_LEN];

    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }

        snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);

        struct stat st;
        if (lstat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
            remove_dir_contents(path);
            rmdir(path);
        } else {
            unlink(path);
        }
    }

    closedir(d);
}

/* 获取块设备总字节数 */
static int get_block_dev_size(const char *dev_path, uint64_t *out_bytes)
{
    if (!dev_path || !out_bytes) {
        return -1;
    }

    int fd = open(dev_path, O_RDONLY);
    if (fd < 0) {
        perror("OTA: open block device failed");
        return -1;
    }

    uint64_t bytes = 0;
    if (ioctl(fd, BLKGETSIZE64, &bytes) != 0) {
        perror("OTA: ioctl BLKGETSIZE64 failed");
        HubLog(HUB_LOG_ERROR, "OTA: ioctl BLKGETSIZE64 failed", true, db);
        close(fd);
        return -1;
    }

    close(fd);
    *out_bytes = bytes;
    return 0;
}

/* 获取单个文件字节数 */
static int get_file_size_bytes(const char *file_path, uint64_t *out_size)
{
    if (!file_path || !out_size) {
        return -1;
    }

    struct stat st;
    if (stat(file_path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0) {
        perror("OTA: stat target file failed");
        HubLog(HUB_LOG_ERROR, "OTA: stat target file failed", true, db);
        return -1;
    }

    *out_size = (uint64_t)st.st_size;
    return 0;
}

// /* 递归统计目录内普通文件总字节数 */
// static uint64_t calc_dir_files_bytes(const char *dir)
// {
//     DIR *d = opendir(dir);
//     if (!d) {
//         return 0;
//     }

//     uint64_t total = 0;
//     struct dirent *ent;
//     char path[CJSON_MEMBER_BUF_LEN];

//     while ((ent = readdir(d)) != NULL) {
//         if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
//             continue;
//         }
//         snprintf(path, sizeof(path), "%s/%s", dir, ent->d_name);

//         struct stat st;
//         if (lstat(path, &st) != 0) {
//             continue;
//         }
//         if (S_ISDIR(st.st_mode)) {
//             total += calc_dir_files_bytes(path);
//         } else if (S_ISREG(st.st_mode) && st.st_size > 0) {
//             total += (uint64_t)st.st_size;
//         }
//     }

//     closedir(d);
//     return total;
// }

/* 在 work_dir 中定位 manifest 声明的文件路径（支持平铺或同名子目录） */
static int resolve_extracted_file(const char *work_dir, const char *rel_name,
                                  char *out_path, size_t out_sz)
{
    char candidate[CJSON_MEMBER_BUF_LEN];

    /* 1. 直接在 work_dir 下查找 */
    snprintf(candidate, sizeof(candidate), "%s/%s", work_dir, rel_name);
    if (access(candidate, F_OK) == 0) {
        if (strlen(candidate) >= out_sz) {
            return -1;
        }
        strcpy(out_path, candidate);
        return 0;
    }

    /* 2. 若包内带顶层目录，遍历一层子目录查找 */
    DIR *d = opendir(work_dir);
    if (!d) {
        return -1;
    }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        snprintf(candidate, sizeof(candidate), "%s/%s", work_dir, ent->d_name);
        struct stat st;
        if (stat(candidate, &st) == 0 && S_ISDIR(st.st_mode)) {
            snprintf(candidate, sizeof(candidate), "%s/%s/%s", work_dir, ent->d_name, rel_name);
            if (access(candidate, F_OK) == 0) {
                if (strlen(candidate) >= out_sz) {
                    closedir(d);
                    return -1;
                }
                strcpy(out_path, candidate);
                closedir(d);
                return 0;
            }
        }
    }

    closedir(d);
    return -1;
}

/* 从 /proc/cmdline 解析 root=/dev/mmcblkXpY 中的 Y 值 */
static int parse_cmdline_root_part(const char *cmdline_path, const char *mmc_prefix, int *out_y)
{
    if (!cmdline_path || !mmc_prefix || !out_y) {
        return -1;
    }
    
#if OTA_TEST
    static int test_y = OTA_ROOTFS_PART_A; // 用于测试时的默认值
    (test_y == OTA_ROOTFS_PART_A) ? (test_y = OTA_ROOTFS_PART_B) : (test_y = OTA_ROOTFS_PART_A);
    *out_y = test_y; // 默认返回 OTA_ROOTFS_PART_A 或 OTA_ROOTFS_PART_B 交替值，便于测试
    return 0;
#endif

    char *buf = read_file_to_buf(cmdline_path);
    if (!buf) {
        HubLog(HUB_LOG_ERROR, "OTA: read cmdline failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: read cmdline failed", false, NULL);
        return -1;
    }

    char pattern[CJSON_MEMBER_BUF_LEN];
    snprintf(pattern, sizeof(pattern), "root=/dev/%sp", mmc_prefix);

    char *pos = strstr(buf, pattern);
    if (!pos) {
        HubLog(HUB_LOG_ERROR, "OTA: root mmc partition not found in cmdline", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: root mmc partition not found in cmdline", false, NULL);
        free(buf);
        return -1;
    }

    pos += strlen(pattern);
    if (!isdigit((unsigned char)*pos)) {
        HubLog(HUB_LOG_ERROR, "OTA: invalid partition suffix in cmdline", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: invalid partition suffix in cmdline", false, NULL);
        free(buf);
        return -1;
    }

    int y = atoi(pos);
    free(buf);

    if (y <= 0) {
        return -1;
    }

    *out_y = y;
    return 0;
}

/* 将镜像文件 dd 到指定分区，并先校验分区容量 */
static int dd_image_to_part(const char *img_path, const char *part_dev)
{
    uint64_t img_bytes = 0;
    uint64_t part_bytes = 0;

    if (get_file_size_bytes(img_path, &img_bytes) != 0) {
        return -1;
    }
    if (get_block_dev_size(part_dev, &part_bytes) != 0) {
        return -1;
    }

    if (part_bytes < img_bytes) {
        HubLog(HUB_LOG_ERROR, "OTA: partition size < rootfs size, abort!", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: partition size < rootfs size, abort!", false, NULL);
        return -1;
    }

    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(cmd, sizeof(cmd),
             "dd if='%s' of='%s' bs=1M conv=fsync status=none",
             img_path, part_dev);

    printf("[INFO] OTA: dd '%s' -> '%s' (%llu bytes) ...\n", img_path, part_dev, (unsigned long long)img_bytes);

    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: dd failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: dd failed", false, NULL);
        return -1;
    }

    return 0;
}

/* 处理 zImage / dtb：挂载 boot 分区 -> 校验容量 -> 备份原内容 -> 清空分区 -> 拷贝新文件 -> 卸载 */
static int deploy_boot_files(const char *const *boot_files, size_t boot_cnt)
{
    char boot_dev[CJSON_MEMBER_BUF_LEN];
    snprintf(boot_dev, sizeof(boot_dev), "/dev/%sp%d", OTA_MMC_DEV_PREFIX, OTA_BOOT_PART_NUM);

    uint64_t boot_part_bytes = 0;
    if (get_block_dev_size(boot_dev, &boot_part_bytes) != 0) {
        return -1;
    }

    uint64_t new_files_bytes = 0;
    for (size_t i = 0; i < boot_cnt; i++) {
        uint64_t fsz = 0;
        if (get_file_size_bytes(boot_files[i], &fsz) != 0) {
            return -1;
        }
        new_files_bytes += fsz;
    }

    // printf("ensure_dir_exists(OTA_BOOT_MOUNT_DIR)\r\n");
    if (ensure_dir_exists(OTA_BOOT_MOUNT_DIR) != 0) {
        return -1;
    }
    // printf("ensure_dir_exists(OTA_BOOT_MOUNT_DIR) ok\r\n");

    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(cmd, sizeof(cmd), "mount '%s' '%s'", boot_dev, OTA_BOOT_MOUNT_DIR);
    // printf("cmd: %s\r\n", cmd);
    // printf("OTA: mounting '%s' to '%s' ...\n", boot_dev, OTA_BOOT_MOUNT_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: mount boot partition failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: mount boot partition failed", false, NULL);
        return -1;
    }

    /* 重建干净的备份目录 */
    if (ensure_dir_exists(OTA_BOOT_BACKUP_DIR) != 0) {
        goto umount_only;
    }
    // remove_dir_contents(OTA_BOOT_BACKUP_DIR);

    // snprintf(cmd, sizeof(cmd), "ls '%s/'", OTA_BOOT_MOUNT_DIR);
    // if (system(cmd) != 0) {
    //     HubLog(HUB_LOG_ERROR, "OTA: boot partition copy to backup failed", true, db);
    //     HubLog(HUB_LOG_ERROR, "OTA: boot partition copy to backup failed", false, NULL);
    // }

    // usleep(500000);

    /* 拷贝分区原有内容到指定备份目录 */
    snprintf(cmd, sizeof(cmd), "cp -f '%s/'* '%s/'", OTA_BOOT_MOUNT_DIR, OTA_BOOT_BACKUP_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: boot partition copy to backup failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: boot partition copy to backup failed", false, NULL);
        goto umount_only;
    }

    /* 比较分区与 zImage+dtb 大小，小于分区容量则报错中止 */
    // uint64_t existing_bytes = calc_dir_files_bytes(OTA_BOOT_BACKUP_DIR);
    uint64_t required_bytes = new_files_bytes;
    if (boot_part_bytes < required_bytes) {
        HubLog(HUB_LOG_ERROR, "OTA: boot files size too large", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: boot files size too large", false, NULL);
        goto umount_only;
    }

    /* 删除分区内容 */
    remove_dir_contents(OTA_BOOT_MOUNT_DIR);

    // /* 恢复备份内容（若新包中存在同名 zImage/dtb 则稍后覆盖） */
    // snprintf(cmd, sizeof(cmd), "cp -a '%s/.' '%s/'", OTA_BOOT_BACKUP_DIR, OTA_BOOT_MOUNT_DIR);
    // if (system(cmd) != 0) {
    //     fprintf(stderr, "OTA: restore backup to '%s' failed\n", OTA_BOOT_MOUNT_DIR);
    //     goto umount_only;
    // }

    /* 将解压出的 zImage / dtb 拷贝到挂载分区 */
    for (size_t i = 0; i < boot_cnt; i++) {
        snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s/'", boot_files[i], OTA_BOOT_MOUNT_DIR);
        printf("[INFO] OTA: copying '%s' -> '%s/'\n", boot_files[i], OTA_BOOT_MOUNT_DIR);
        if (system(cmd) != 0) {
            HubLog(HUB_LOG_ERROR, "OTA: copy boot files failed", true, db);
            HubLog(HUB_LOG_ERROR, "OTA: copy boot files failed", false, NULL);
            goto umount_only;
        }
    }

    sync();

    snprintf(cmd, sizeof(cmd), "umount '%s'", OTA_BOOT_MOUNT_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: umount failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: umount failed", false, NULL);
        return -1;
    }

    return 0;

umount_only:
    snprintf(cmd, sizeof(cmd), "umount '%s'", OTA_BOOT_MOUNT_DIR);
    system(cmd);
    return -1;
}

/* 设置 U-Boot 环境变量 */
static int update_uboot_env(int target_part_num)
{
    char cmd[CJSON_MEMBER_BUF_LEN];

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %d", OTA_UBOOT_ENV_ROOTFS_PART, target_part_num);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv rootfs_part failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv rootfs_part failed", false, NULL);
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %d", OTA_UBOOT_ENV_ROOTFS_PART_BACKUP, target_part_num == OTA_ROOTFS_PART_A ? OTA_ROOTFS_PART_B : OTA_ROOTFS_PART_A);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv rootfs_part_backup failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv rootfs_part_backup failed", false, NULL);
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s", OTA_UBOOT_ENV_UPGRADE_AVAIL, OTA_UBOOT_VAL_UPGRADE_AVAIL);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv upgrade_available failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv upgrade_available failed", false, NULL);
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s", OTA_UBOOT_ENV_BOOTCOUNT, OTA_UBOOT_VAL_BOOTCOUNT);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv bootcount failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv bootcount failed", false, NULL);
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s", OTA_UBOOT_ENV_BOOTLIMIT, OTA_UBOOT_VAL_BOOTLIMIT);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv bootlimit failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: fw_setenv bootlimit failed", false, NULL);
        return -1;
    }

    printf("[INFO] OTA: U-Boot env updated (%s=%d, %s=%d, %s=%s, %s=%s, %s=%s)\n",
            OTA_UBOOT_ENV_ROOTFS_PART, target_part_num,
            OTA_UBOOT_ENV_ROOTFS_PART_BACKUP, target_part_num == OTA_ROOTFS_PART_A ? OTA_ROOTFS_PART_B : OTA_ROOTFS_PART_A,
            OTA_UBOOT_ENV_UPGRADE_AVAIL, OTA_UBOOT_VAL_UPGRADE_AVAIL,
            OTA_UBOOT_ENV_BOOTCOUNT, OTA_UBOOT_VAL_BOOTCOUNT,
            OTA_UBOOT_ENV_BOOTLIMIT, OTA_UBOOT_VAL_BOOTLIMIT);

    return 0;
}

/* 新增辅助函数：校验路径若为软链接，其本体文件是否存在且有效；返回解析后的真实路径 */
static int verify_and_resolve_regular_or_symlink(const char *path,
                                                 char *resolved_out,
                                                 size_t resolved_sz)
{
    struct stat lst;
    if (lstat(path, &lst) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: lstat rootfs path failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: lstat rootfs path failed", false, NULL);
        return -1;
    }

    char target_path[CJSON_MEMBER_BUF_LEN];
    if (S_ISLNK(lst.st_mode)) {
        ssize_t rlen = readlink(path, target_path, sizeof(target_path) - 1);
        if (rlen <= 0) {
            HubLog(HUB_LOG_ERROR, "OTA: readlink rootfs symlink failed", true, db);
            HubLog(HUB_LOG_ERROR, "OTA: readlink rootfs symlink failed", false, NULL);
            return -1;
        }
        target_path[rlen] = '\0';

        /* 若软链接是相对路径，则相对于软链接所在目录拼接 */
        if (target_path[0] != '/') {
            char dir_buf[CJSON_MEMBER_BUF_LEN];
            snprintf(dir_buf, sizeof(dir_buf), "%s", path);
            char *slash = strrchr(dir_buf, '/');
            if (slash) {
                *slash = '\0';
                char combined[CJSON_MEMBER_BUF_LEN];
                snprintf(combined, sizeof(combined), "%s/%s", dir_buf, target_path);
                snprintf(target_path, sizeof(target_path), "%s", combined);
            }
        }
    } else {
        snprintf(target_path, sizeof(target_path), "%s", path);
    }

    /* 检查软链接指向的本体（或普通文件本身）是否存在且为常规文件 */
    struct stat tst;
    if (stat(target_path, &tst) != 0 || !S_ISREG(tst.st_mode) || tst.st_size <= 0) {
        HubLog(HUB_LOG_ERROR, "OTA: rootfs target file missing or invalid", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: rootfs target file missing or invalid", false, NULL);
        return -1;
    }

    if (resolved_out && resolved_sz > 0) {
        if (strlen(target_path) >= resolved_sz) {
            return -1;
        }
        strcpy(resolved_out, target_path);
    }
    return 0;
}

/* 解析 manifest.json 并完成 zImage/dtb、ext2/ext4 与 U-Boot 环境变量更新 */
int ota_apply_extracted_files(const char *work_dir, int *out_target_p)
{
    int ret = -1;
    char manifest_path[CJSON_MEMBER_BUF_LEN];
    char *manifest_str = NULL;
    cJSON *manifest_json = NULL;

    char **boot_paths = NULL;
    size_t boot_count = 0;

    char ext2_path[CJSON_MEMBER_BUF_LEN] = {0};
    char ext4_path[CJSON_MEMBER_BUF_LEN] = {0};
    int has_ext2 = 0;
    int has_ext4 = 0;

    if (!work_dir) {
        return -1;
    }

    if (resolve_extracted_file(work_dir, OTA_MANIFEST_FILENAME,
                               manifest_path, sizeof(manifest_path)) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: manifest.json not found", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: manifest.json not found", false, NULL);
        goto out;
    }

    manifest_str = read_file_to_buf(manifest_path);
    if (!manifest_str) {
        HubLog(HUB_LOG_ERROR, "OTA: read manifest.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: read manifest.json failed", false, NULL);
        goto out;
    }

    manifest_json = cJSON_Parse(manifest_str);
    if (!manifest_json) {
        HubLog(HUB_LOG_ERROR, "OTA: parse manifest.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: parse manifest.json failed", false, NULL);
        goto out;
    }

    const cJSON *files_obj = cJSON_GetObjectItemCaseSensitive(manifest_json, "files");
    if (!cJSON_IsObject(files_obj)) {
        HubLog(HUB_LOG_ERROR, "OTA: 'files' object missing in manifest.json", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: 'files' object missing in manifest.json", false, NULL);
        goto out;
    }

    const cJSON *entry = NULL;
    cJSON_ArrayForEach(entry, files_obj) {
        if (!entry->string) {
            continue;
        }
        const char *fname = entry->string;
        size_t flen = strlen(fname);

        int is_zimage = (strcmp(fname, OTA_ZIMAGE_FILENAME) == 0);
        int is_dtb = (flen >= 4 && strcmp(fname, OTA_DTB_FILENAME) == 0);
        int is_ext4 = (flen >= 5 && strcmp(fname + flen - 5, ".ext4") == 0);
        int is_ext2 = (flen >= 5 && strcmp(fname + flen - 5, ".ext2") == 0);

        if (is_zimage || is_dtb) {
            char resolved[CJSON_MEMBER_BUF_LEN];
            if (resolve_extracted_file(work_dir, fname, resolved, sizeof(resolved)) != 0) {
                HubLog(HUB_LOG_ERROR, "OTA: boot file missing after extract", true, db);
                HubLog(HUB_LOG_ERROR, "OTA: boot file missing after extract", false, NULL);
                goto out;
            }
            char **tmp = realloc(boot_paths, (boot_count + 1) * sizeof(char *));
            if (!tmp) {
                goto out;
            }
            boot_paths = tmp;
            boot_paths[boot_count] = strdup(resolved);
            if (!boot_paths[boot_count]) {
                goto out;
            }
            boot_count++;
        }

        if (is_ext4) {
            char extracted_ext4[CJSON_MEMBER_BUF_LEN];
            if (resolve_extracted_file(work_dir, fname, extracted_ext4, sizeof(extracted_ext4)) != 0) {
                HubLog(HUB_LOG_ERROR, "OTA: ext4 file missing after extract", true, db);
                HubLog(HUB_LOG_ERROR, "OTA: ext4 file missing after extract", false, NULL);
                goto out;
            }
            /* 校验 ext4 是否为软链接及本体是否存在，并解析真实镜像路径 */
            if (verify_and_resolve_regular_or_symlink(extracted_ext4, ext4_path, sizeof(ext4_path)) != 0) {
                goto out;
            }
            has_ext4 = 1;
        } else if (is_ext2) {
            char extracted_ext2[CJSON_MEMBER_BUF_LEN];
            if (resolve_extracted_file(work_dir, fname, extracted_ext2, sizeof(extracted_ext2)) != 0) {
                HubLog(HUB_LOG_ERROR, "OTA: ext2 file missing after extract", true, db);
                HubLog(HUB_LOG_ERROR, "OTA: ext2 file missing after extract", false, NULL);
                goto out;
            }
            /* 校验 ext2 是否为软链接及本体是否存在，并解析真实镜像路径 */
            if (verify_and_resolve_regular_or_symlink(extracted_ext2, ext2_path, sizeof(ext2_path)) != 0) {
                goto out;
            }
            has_ext2 = 1;
        }
    }

    /* 1. 若存在 zImage 或 dtb，部署到 boot 分区 */
    if (boot_count > 0) {
        HubLog(HUB_LOG_INFO, "OTA: deploying boot files...", false, NULL);
        if (deploy_boot_files((const char *const *)boot_paths, boot_count) != 0) {
            goto out;
        }
    }

    /* 2. 处理 ext4 / ext2 根文件系统镜像 */
    int target_p = -1;
    const char *selected_img = NULL;

    if (has_ext4) {
        int cur_y = 0;
        if (parse_cmdline_root_part(OTA_PROC_CMDLINE_PATH, OTA_MMC_DEV_PREFIX, &cur_y) != 0) {
            goto out;
        }
        if (cur_y == OTA_ROOTFS_PART_A) {
            target_p = OTA_ROOTFS_PART_B;
        } else if (cur_y == OTA_ROOTFS_PART_B) {
            target_p = OTA_ROOTFS_PART_A;
        } else {
            HubLog(HUB_LOG_ERROR, "OTA: unexpected current root partition", true, db);
            HubLog(HUB_LOG_ERROR, "OTA: unexpected current root partition", false, NULL);
            goto out;
        }
        selected_img = ext4_path;
    } else if (has_ext2) {
        int cur_y = 0;
        if (parse_cmdline_root_part(OTA_PROC_CMDLINE_PATH, OTA_MMC_DEV_PREFIX, &cur_y) != 0) {
            goto out;
        }
        if (cur_y == OTA_ROOTFS_PART_A) {
            target_p = OTA_ROOTFS_PART_B;
        } else if (cur_y == OTA_ROOTFS_PART_B) {
            target_p = OTA_ROOTFS_PART_A;
        } else {
            HubLog(HUB_LOG_ERROR, "OTA: unexpected current root partition", true, db);
            HubLog(HUB_LOG_ERROR, "OTA: unexpected current root partition", false, NULL);
            goto out;
        }
        selected_img = ext2_path;
    }

    if (selected_img && target_p > 0) {
        char target_dev[CJSON_MEMBER_BUF_LEN];
        snprintf(target_dev, sizeof(target_dev), "/dev/%sp%d", OTA_MMC_DEV_PREFIX, target_p);
        if (dd_image_to_part(selected_img, target_dev) != 0) {
            goto out;
        }
    }

    /* 3. 前面所有操作均成功后，更新 U-Boot 环境变量 */
    if (target_p > 0) {
        if (update_uboot_env(target_p) != 0) {
            goto out;
        }
        if (out_target_p) {
            *out_target_p = target_p;
        }
    }

    ret = 0;

out:
    if (boot_paths) {
        for (size_t i = 0; i < boot_count; i++) {
            free(boot_paths[i]);
        }
        free(boot_paths);
    }
    if (manifest_json) cJSON_Delete(manifest_json);
    free(manifest_str);
    return ret;
}

static int backup_local_version(const char *src, const char *dst)
{
    if (!src || !dst) {
        return -1;
    }

    int in_fd = open(src, O_RDONLY);
    if (in_fd < 0) {
        perror("OTA: open local_version.json for backup failed");
        return -1;
    }

    int out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out_fd < 0) {
        perror("OTA: open local_version.json.bak failed");
        close(in_fd);
        return -1;
    }

    char buf[512];
    ssize_t n;
    int ok = 1;
    while ((n = read(in_fd, buf, sizeof(buf))) > 0) {
        if (write_all(out_fd, buf, (size_t)n) != n) {
            ok = 0;
            break;
        }
    }
    if (n < 0) {
        ok = 0;
    }

    if (ok) {
        fsync(out_fd);
    }
    close(out_fd);
    close(in_fd);
    return ok ? 0 : -1;
}

int ota_check_and_fetch(void)
{
    int ret = 0;
    char *local_str = NULL;
    char *remote_str = NULL;
    cJSON *local_json = NULL;
    cJSON *remote_json = NULL;

    if (ensure_dir_exists(OTA_WORK_DIR) != 0) {
        ret = -1;
        goto cleanup;
    }

    /* 1. 检查本地 local_version.json，不存在则创建默认值 */
    if (access(LOCAL_VERSION_JSON_PATH, F_OK) != 0) {
        printf("OTA: '%s' not found, creating default...\n", LOCAL_VERSION_JSON_PATH);
        HubLog(HUB_LOG_WARN, "OTA: local version info not found, creating default...", true, db);
        HubLog(HUB_LOG_WARN, "OTA: local version info not found, creating default...", false, NULL);
        if (create_default_local_version(LOCAL_VERSION_JSON_PATH) != 0) {
            ret = -2;     
            goto cleanup;
        }
    }

    local_str = read_file_to_buf(LOCAL_VERSION_JSON_PATH);
    if (!local_str) {
        HubLog(HUB_LOG_ERROR, "OTA: read local_version.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: read local version info failed", false, NULL);
        ret = -3;
        goto cleanup;
    }

    local_json = cJSON_Parse(local_str);
    if (!local_json) {
        HubLog(HUB_LOG_ERROR, "OTA: parse local json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: parse local version info failed", false, NULL);
        ret = -4;
        goto cleanup;
    }

    const cJSON *loc_ver_item = cJSON_GetObjectItemCaseSensitive(local_json, OTA_PACKET_JSON_VERSION);
    const cJSON *loc_time_item = cJSON_GetObjectItemCaseSensitive(local_json, OTA_PACKET_JSON_BUILD_TIME);
    if (!cJSON_IsString(loc_ver_item) || !loc_ver_item->valuestring ||
        !cJSON_IsString(loc_time_item) || !loc_time_item->valuestring) {
        HubLog(HUB_LOG_ERROR, "OTA: invalid fields in local_version.json", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: invalid fields in local version info", false, NULL);
        ret = -5;
        goto cleanup;
    }

    /* 2. wget 下载远端 latest.json */
    char remote_latest_path[CJSON_MEMBER_BUF_LEN];
    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(remote_latest_path, sizeof(remote_latest_path), "%s/%s", OTA_WORK_DIR, OTA_SERVER_LATEST_JSON);
    snprintf(cmd, sizeof(cmd), "wget -O '%s' '%s%s'", remote_latest_path, OTA_SERVER_HTTP_URL, OTA_SERVER_LATEST_JSON);

    HubLog(HUB_LOG_INFO, "OTA: fetching packet ...\n", true, db);
    HubLog(HUB_LOG_INFO, "OTA: fetching packet ...\n", false, NULL);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: wget latest.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: wget latest.json failed", false, NULL);
        ret = -6;
        goto cleanup;
    }

    remote_str = read_file_to_buf(remote_latest_path);
    if (!remote_str) {
        HubLog(HUB_LOG_ERROR, "OTA: read downloaded latest.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: read downloaded latest.json failed", false, NULL);
        ret = -7;
        goto cleanup;
    }

    remote_json = cJSON_Parse(remote_str);
    if (!remote_json) {
        HubLog(HUB_LOG_ERROR, "OTA: parse remote latest.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: parse remote latest.json failed", false, NULL);
        ret = -8;
        goto cleanup;
    }

    const cJSON *rem_ver_item = cJSON_GetObjectItemCaseSensitive(remote_json, OTA_PACKET_JSON_VERSION);
    const cJSON *rem_time_item = cJSON_GetObjectItemCaseSensitive(remote_json, OTA_PACKET_JSON_BUILD_TIME);
    const cJSON *rem_pkg_item = cJSON_GetObjectItemCaseSensitive(remote_json, OTA_PACKET_JSON_PACKAGE);
    const cJSON *rem_sha_item = cJSON_GetObjectItemCaseSensitive(remote_json, OTA_PACKET_JSON_SHA256);

    if (!cJSON_IsString(rem_ver_item) || !rem_ver_item->valuestring ||
        !cJSON_IsString(rem_time_item) || !rem_time_item->valuestring ||
        !cJSON_IsString(rem_pkg_item) || !rem_pkg_item->valuestring ||
        !cJSON_IsString(rem_sha_item) || !rem_sha_item->valuestring) {
        HubLog(HUB_LOG_ERROR, "OTA: missing required fields in latest.json", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: missing required fields in latest.json", false, NULL);
        ret = -9;
        goto cleanup;
    }

    const char *loc_ver = loc_ver_item->valuestring;
    const char *loc_time = loc_time_item->valuestring;
    const char *rem_ver = rem_ver_item->valuestring;
    const char *rem_time = rem_time_item->valuestring;
    const char *rem_pkg = rem_pkg_item->valuestring;
    const char *rem_sha = rem_sha_item->valuestring;

    printf("OTA: local  version=%s, build_time=%s\n", loc_ver, loc_time);
    printf("OTA: remote version=%s, build_time=%s, pkg=%s\n", rem_ver, rem_time, rem_pkg);

    /* 3. 判断 version 和 build_time 是否均比本地高 */
    int ver_cmp = compare_semver(rem_ver, loc_ver);
    int time_cmp = compare_build_time(rem_time, loc_time);
    if (!(ver_cmp > 0 && time_cmp > 0)) {
        printf("[INFO]OTA: no newer release (ver_cmp=%d, time_cmp=%d), skip upgrade.\n",
               ver_cmp, time_cmp);
        ret = 1;
        goto cleanup;
    }

    /* 4. 下载升级包 */
    char pkg_local_path[CJSON_MEMBER_BUF_LEN];
    snprintf(pkg_local_path, sizeof(pkg_local_path), "%s/%s", OTA_WORK_DIR, rem_pkg);
    snprintf(cmd, sizeof(cmd), "wget -O '%s' '%s%s'",
             pkg_local_path, OTA_SERVER_HTTP_URL, rem_pkg);

    printf("[INFO]OTA: downloading package %s ...\n", rem_pkg);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: wget package failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: wget package failed", false, NULL);
        printf("%s\r\n", cmd);
        ret = -10;
        goto cleanup;
    }

    /* 5. 计算下载包的 sha256 并与 latest.json 比对 */
    char actual_sha[65] = {0};
    char expected_sha[65] = {0};
    HubLog(HUB_LOG_INFO, "OTA: verifying package sha256 ...", false, NULL);
    if (calc_sha256_hex(pkg_local_path, actual_sha, sizeof(actual_sha)) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: calculate packet sha256 failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: calculate packet sha256 failed", false, NULL);
        ret = -11;
        goto cleanup;
    }

    snprintf(expected_sha, sizeof(expected_sha), "%s", rem_sha);
    for (size_t i = 0; expected_sha[i]; i++) {
        if (expected_sha[i] >= 'A' && expected_sha[i] <= 'F') {
            expected_sha[i] = (char)(expected_sha[i] - 'A' + 'a');
        }
    }

    if (strcmp(actual_sha, expected_sha) != 0) {
        printf("[ERROR]OTA SHA256: expected=%s, actual=%s\n", expected_sha, actual_sha);
        HubLog(HUB_LOG_ERROR, "OTA: packet sha256 mismatch!", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: packet sha256 mismatch!", false, NULL);
        ret = -12;
        goto cleanup;
    }
    printf("[INFO]OTA: sha256 verified OK (%s)\n", actual_sha);

    /* 6. 解压升级包到工作目录 */
    snprintf(cmd, sizeof(cmd), "tar -vxf '%s' -C '%s'", pkg_local_path, OTA_WORK_DIR);
    HubLog(HUB_LOG_INFO, "OTA: extracting package ...", true, db);
    HubLog(HUB_LOG_INFO, "OTA: extracting package ...", false, NULL);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: extract package failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: extract package failed", false, NULL);
        ret = -13;
        goto cleanup;
    }

    HubLog(HUB_LOG_INFO, "OTA: package extracted successfully.", true, db);
    HubLog(HUB_LOG_INFO, "OTA: package extracted successfully.", false, NULL);

    /* 部署 zImage/dtb 与 ext2/ext4 镜像，并更新 U-Boot 环境变量 */
    int target_rootfs_part = -1;
    if (ota_apply_extracted_files(OTA_WORK_DIR, &target_rootfs_part) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: apply extracted files failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: apply extracted files failed", false, NULL);
        ret = -14;
        goto cleanup;
    }

    /* 部署成功后、写入新版本号之前，先备份旧版本号，供 watchdogd 在回滚时恢复 */
    if (backup_local_version(LOCAL_VERSION_JSON_PATH,
                             LOCAL_VERSION_BACKUP_JSON_PATH) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: backup local_version.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: backup local_version.json failed", false, NULL);
        ret = -15;
        goto cleanup;
    }

    if (save_local_version(LOCAL_VERSION_JSON_PATH, rem_ver, rem_time) != 0) {
        HubLog(HUB_LOG_ERROR, "OTA: update local version failed", true, db);
        HubLog(HUB_LOG_ERROR, "OTA: update local version failed", false, NULL);
        ret = -16;
        goto cleanup;
    }
           
    ret = 0;

cleanup:
    if (remote_json) cJSON_Delete(remote_json);
    if (local_json) cJSON_Delete(local_json);
    free(remote_str);
    free(local_str);

    /* 清空 OTA_WORK_DIR 下所有残留文件 */
    HubLog(HUB_LOG_INFO, "OTA: cleaning up work dir", false, NULL);
    remove_dir_contents(OTA_WORK_DIR);

    return ret;
}

void *Update_Thread(void *arg){
    int ret = 0;
    int k = 0;
    while(!g_quit){
        if(k++ >= OTA_CHECK_INTERVAL_SEC){
            k = 0;
            ret = ota_check_and_fetch();
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "ota update failed", false, NULL);
                HubLog(HUB_LOG_WARN, "ota update failed", true, db);
            }
        }
        sleep(1);
    }
deinit:
    g_quit = 1;
    
    HubLog(HUB_LOG_WARN, "ota update thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "ota update thread exit", true, db);

    return (void *)0;
}

int main(void){
    int ret=0;
    struct sigaction sa = {0};
    unsigned int heartbeats = 0;
    pthread_t pthread = 0;

    sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出

    HubLog_Init(OTAAGENT_APPNAME);

    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
        goto deinit;
    }

    sa.sa_handler = QuitSignal_Handler;
    sa.sa_flags = 0;
    ret = sigaction(SIGINT, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }
    ret = sigaction(SIGTERM, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }

    //创建 otaagent socket
    otaagent_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (otaagent_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "creat socket", true, db);
        ret = otaagent_socket_fd;
        goto deinit;
    }

    ret = pthread_create(&pthread, NULL, Update_Thread, NULL);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to create thread", true, db);
        goto deinit;
    }


    while(!g_quit){
        ret = CJson_SocketSend(WATCHDOGD_OBJECT_OTAAGENT_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, otaagent_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
        if(ret < 0)
            HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);
        
        sleep(1);
    }

deinit:
    g_quit = 1;
    int ret_pthread;

    if(pthread){
        ret_pthread = pthread_join(pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }

    HubLog(HUB_LOG_WARN, "otaagent exit", false, NULL);
    HubLog(HUB_LOG_WARN, "otaagent exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    return ret;
}