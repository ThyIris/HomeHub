#include "hub.h"
#include "hub_log.h"
#include "jsonrpc.h"

#define SOCKET_PATH_BUFF_LEN    128

sqlite3 *db = NULL;

static Heartbeat_t heartbeat[] = {
    [0] = {
        .socket_path = HUBCORE_SOCKET_PATHNAME,
        .object_name = WATCHDOGD_OBJECT_HUBCORE_NAME,
    },
    [1] = {
        .object_name = WATCHDOGD_OBJECT_SENSORD_NAME,
    },
    [2] = {
        .socket_path = CTRLD_SOCKET_PATHNAME,
        .object_name = WATCHDOGD_OBJECT_CTRLD_NAME,
    },
    [3] = {
        .socket_path = VIDEOD_SOCKET_PATHNAME,
        .object_name = WATCHDOGD_OBJECT_VIDEOD_NAME,
    },
    [4] = {
        .socket_path = GUID_SOCKET_PATHNAME,
        .object_name = WATCHDOGD_OBJECT_GUID_NAME,
    },
    [5] = {
        .object_name = WATCHDOGD_OBJECT_OTAAGENT_NAME,
    },
};

static volatile sig_atomic_t g_quit;
static void QuitSignal_Handler(int sig){
    g_quit = 1;
}

static const char *hb_get_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? (slash + 1) : path;
}

static char hb_get_proc_state(const char *pid_str) {
    char path[256], buf[1024];
    snprintf(path, sizeof(path), "/proc/%s/stat", pid_str);

    int fd = open(path, O_RDONLY);
    if (fd < 0) return '\0';

    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return '\0';
    buf[n] = '\0';

    char *rparen = strrchr(buf, ')');
    if (!rparen) return '\0';

    char *p = rparen + 1;
    while (*p == ' ' || *p == '\t') p++;
    return *p ? *p : '\0';
}

static bool hb_match_pid_name(const char *pid_str, const char *target_base) {
    char path[256], buf[512];

    snprintf(path, sizeof(path), "/proc/%s/cmdline", pid_str);
    int fd = open(path, O_RDONLY);
    if (fd >= 0) {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        if (n > 0) {
            buf[n] = '\0';
            return strcmp(hb_get_basename(buf), target_base) == 0;
        }
    }

    // snprintf(path, sizeof(path), "/proc/%s/comm", pid_str);
    // fd = open(path, O_RDONLY);
    // if (fd >= 0) {
    //     ssize_t n = read(fd, buf, sizeof(buf) - 1);
    //     close(fd);
    //     if (n > 0) {
    //         buf[n] = '\0';
    //         char *nl = strchr(buf, '\n');
    //         if (nl) *nl = '\0';

    //         char truncated[16];
    //         snprintf(truncated, sizeof(truncated), "%.15s", target_base);
    //         return strcmp(buf, truncated) == 0;
    //     }
    // }
    return false;
}

// [新增] 向匹配进程发送信号（跳过自身和僵尸进程）
static void SignalProcessByPath(const char *exe_path, int sig) {
    if (!exe_path || exe_path[0] == '\0') return;

    const char *target_base = hb_get_basename(exe_path);
    pid_t self_pid = getpid();

    DIR *dir = opendir("/proc");
    if (!dir) {
        perror("opendir /proc");
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        bool is_pid = true;
        for (const char *p = entry->d_name; *p; p++) {
            if (!isdigit((unsigned char)*p)) {
                is_pid = false;
                break;
            }
        }
        if (!is_pid) continue;

        pid_t pid = (pid_t)strtol(entry->d_name, NULL, 10);
        if (pid <= 1 || pid == self_pid) continue;
        if (hb_get_proc_state(entry->d_name) == 'Z') continue;

        if (hb_match_pid_name(entry->d_name, target_base)) {
            if (kill(pid, sig) < 0 && errno != ESRCH) {
                perror("kill");
            }
        }
    }
    closedir(dir);
}

static void random_sleep_upto_5s(void)
{
    /* 生成 0 ~ 5000 毫秒之间的随机时长 */
    long total_ms = rand() % 5001L;

    struct timespec req = {
        .tv_sec = total_ms / 1000L,
        .tv_nsec = (total_ms % 1000L) * 1000000L
    };

    nanosleep(&req, NULL);
}

// [新增] 用 object_name 作为可执行路径 fork + exec
static pid_t ForkAndExecTarget(char *exe_path, bool no_sleep) {
    if (!exe_path || exe_path[0] == '\0') return -1;

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    } else if (pid == 0) {
        if (!no_sleep) {
            unsigned int seed = (unsigned int)time(NULL) ^
                                (unsigned int)getpid() ^
                                (unsigned int)((uintptr_t)&seed);
            srand(seed);
            random_sleep_upto_5s();
        }
        char *argv[] = {exe_path, NULL};
        execv(exe_path, argv);
        perror("execv");
        _exit(127);
    }
    return pid;
}

// [新增] 杀掉旧进程并重新拉起
static void KillAndRestartTarget(Heartbeat_t *hb, int sig, sqlite3 *db) {
    char log_buf[128];

    if (!hb->object_name || hb->object_name[0] == '\0') return;

    SignalProcessByPath(hb->object_name, sig);

    // [新增] 回收已退出的子进程，避免僵尸进程
    while (waitpid(-1, NULL, WNOHANG) > 0) 
        continue;

    pid_t child_pid = ForkAndExecTarget(hb->object_name, true);
    if (child_pid > 0) {
        snprintf(log_buf, sizeof(log_buf), "restart %s (sig=%d) -> pid=%d", hb->object_name, sig, (int)child_pid);
        HubLog(HUB_LOG_WARN, log_buf, true, db);
    } else {
        snprintf(log_buf, sizeof(log_buf), "restart %s failed", hb->object_name);
        HubLog(HUB_LOG_ERROR, log_buf, true, db);
    }
}

// [新增] 同步执行单条 fw_setenv <key> <value>，返回 0 表示成功
static int RunFwSetenv(const char *key, const char *value) {
    char cmd[CJSON_MEMBER_BUF_LEN];

    if (!key || !value) {
        return -1;
    }

    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s", key, value);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "fw_setenv failed", true, db);
        HubLog(HUB_LOG_ERROR, "fw_setenv failed", false, NULL);
        return -1;
    }

    return 0;
}

// [新增] 检查 heartbeat[] 中所有进程是否均已激活且处于正常存活状态
static bool AreAllHeartbeatsAlive(const Heartbeat_t *hb_list, size_t count, time_t now_sec) {
    if (!hb_list || count == 0) {
        return false;
    }

    for (size_t i = 0; i < count; i++) {
        if (!hb_list[i].active) {
            return false;
        }
        if (hb_list[i].state != HB_STATE_NORMAL) {
            return false;
        }
        if ((now_sec - hb_list[i].heartbeat_time.tv_sec) > HEARTBEAT_TIMEOUT_SECONDS) {
            return false;
        }
    }
    return true;
}

/* [新增] 读取整个文件到 '\0' 结尾的堆缓冲区，失败返回 NULL */
static char *hb_read_file_to_buf(const char *path)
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

/* [新增] 从 /proc/cmdline 解析 root=/dev/<prefix>p<N> 的 N 值，返回 0 表示成功 */
static int hb_parse_cmdline_root_part(const char *cmdline_path,
                                      const char *mmc_prefix, int *out_y)
{
    if (!cmdline_path || !mmc_prefix || !out_y) {
        return -1;
    }

    char *buf = hb_read_file_to_buf(cmdline_path);
    if (!buf) {
        HubLog(HUB_LOG_ERROR, "watchdogd: read cmdline failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: read cmdline failed", false, NULL);
        return -1;
    }

    char pattern[CJSON_MEMBER_BUF_LEN];
    snprintf(pattern, sizeof(pattern), "root=/dev/%sp", mmc_prefix);

    char *pos = strstr(buf, pattern);
    if (!pos) {
        HubLog(HUB_LOG_ERROR, "watchdogd: root mmc partition not found in cmdline", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: root mmc partition not found in cmdline", false, NULL);
        free(buf);
        return -1;
    }

    pos += strlen(pattern);
    if (!isdigit((unsigned char)*pos)) {
        HubLog(HUB_LOG_ERROR, "watchdogd: invalid partition suffix in cmdline", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: invalid partition suffix in cmdline", false, NULL);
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

/* [新增] 用 OTA_BOOT_BACKUP_DIR 里的 zImage/dtb 覆盖 boot 分区
 * 返回 0 表示完全成功，-1 表示失败（此时 boot 分区尽量保持可用） */
static int hb_restore_boot_from_backup(void)
{
    char zimage_src[CJSON_MEMBER_BUF_LEN];
    char dtb_src[CJSON_MEMBER_BUF_LEN];
    char boot_dev[CJSON_MEMBER_BUF_LEN];
    char cmd[CJSON_MEMBER_BUF_LEN];
    struct stat st;
    int mounted = 0;
    int ret = -1;

    snprintf(zimage_src, sizeof(zimage_src), "%s/%s",
             OTA_BOOT_BACKUP_DIR, OTA_ZIMAGE_FILENAME);
    snprintf(dtb_src, sizeof(dtb_src), "%s/%s",
             OTA_BOOT_BACKUP_DIR, OTA_DTB_FILENAME);

    /* 1. 先校验 backup 里的两个文件都完整 */
    if (stat(zimage_src, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: backup zImage missing/invalid", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: backup zImage missing/invalid", false, NULL);
        return -1;
    }
    if (stat(dtb_src, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: backup dtb missing/invalid", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: backup dtb missing/invalid", false, NULL);
        return -1;
    }

    /* 2. 确保挂载点存在（防止首次上电前目录丢失） */
    if (mkdir(OTA_BOOT_MOUNT_DIR, 0755) != 0 && errno != EEXIST) {
        HubLog(HUB_LOG_ERROR, "watchdogd: mkdir boot mount dir failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: mkdir boot mount dir failed", false, NULL);
        return -1;
    }

    /* 3. 挂载 boot 分区 */
    snprintf(boot_dev, sizeof(boot_dev), "/dev/%sp%d",
             OTA_MMC_DEV_PREFIX, OTA_BOOT_PART_NUM);
    snprintf(cmd, sizeof(cmd), "mount '%s' '%s'", boot_dev, OTA_BOOT_MOUNT_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: mount boot partition failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: mount boot partition failed", false, NULL);
        return -1;
    }
    mounted = 1;

    /* 4. 用 cp -f 覆盖，而不是先清空再拷。
     * 这样即使 cp 中途失败，boot 分区至少还留有旧的（新）zImage/dtb，
     * 不会出现"分区被清空导致 U-Boot 完全起不来"的灾难。
     * boot 分区通常只放 2~3 个文件，即使版本间文件名不同，
     * 多出来的旧文件也只是占空间，不影响 U-Boot 加载写死的 zImage / dtb。 */
    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s/'", zimage_src, OTA_BOOT_MOUNT_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: restore zImage failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: restore zImage failed", false, NULL);
        goto out;
    }

    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s/'", dtb_src, OTA_BOOT_MOUNT_DIR);
    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: restore dtb failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: restore dtb failed", false, NULL);
        goto out;
    }

    sync();
    ret = 0;

out:
    if (mounted) {
        snprintf(cmd, sizeof(cmd), "umount '%s'", OTA_BOOT_MOUNT_DIR);
        if (system(cmd) != 0) {
            HubLog(HUB_LOG_ERROR, "watchdogd: umount boot partition failed", true, db);
            HubLog(HUB_LOG_ERROR, "watchdogd: umount boot partition failed", false, NULL);
            if (ret == 0) {
                ret = -1;
            }
        }
    }
    return ret;
}

/* [新增] 读取 U-Boot 环境变量整数值，成功返回 0 */
static int hb_read_uboot_env_int(const char *key, int *out_val)
{
    if (!key || !out_val) {
        return -1;
    }

    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        HubLog(HUB_LOG_ERROR, "watchdogd: popen fw_printenv failed", true, db);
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

    /* 期望格式：key=value */
    char *eq = strchr(line, '=');
    if (!eq) {
        return -1;
    }
    *eq = '\0';
    if (strcmp(line, key) != 0) {
        return -1;
    }

    int val = atoi(eq + 1);
    if (val <= 0) {
        return -1;
    }
    *out_val = val;
    return 0;
}

/* [新增] 用 backup 覆盖 local_version.json
 *   采用 cp-tmp + mv 原子替换：ota 那边正在读 local_version 的极短窗口里
 *   读到的一定是"旧的完整内容"或"新的完整内容"，不会读到一半。
 */
static int hb_restore_local_version(void)
{
    char cmd[CJSON_MEMBER_BUF_LEN];

    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s.tmp' && mv -f '%s.tmp' '%s'",
             LOCAL_VERSION_BACKUP_JSON_PATH, LOCAL_VERSION_JSON_PATH,
             LOCAL_VERSION_JSON_PATH,       LOCAL_VERSION_JSON_PATH);

    if (system(cmd) != 0) {
        HubLog(HUB_LOG_ERROR, "watchdogd: restore local_version.json failed", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: restore local_version.json failed", false, NULL);
        return -1;
    }
    return 0;
}

static int hb_read_uboot_env_str(const char *key, char *out_buf, size_t out_sz)
{
    if (!key || !out_buf || out_sz == 0) {
        return -1;
    }

    char cmd[CJSON_MEMBER_BUF_LEN];
    snprintf(cmd, sizeof(cmd), "fw_printenv %s 2>/dev/null", key);

    FILE *fp = popen(cmd, "r");
    if (!fp) {
        HubLog(HUB_LOG_ERROR, "watchdogd: popen fw_printenv failed", true, db);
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

    line[strcspn(line, "\r\n")] = '\0';

    /* 期望格式：key=value */
    char *eq = strchr(line, '=');
    if (!eq) {
        return -1;
    }
    *eq = '\0';
    if (strcmp(line, key) != 0) {
        return -1;
    }

    const char *val = eq + 1;
    if (strlen(val) >= out_sz) {
        return -1;
    }
    strcpy(out_buf, val);
    return 0;
}

/* [修改] 所有监控进程存活后：
 *   1) 读 /proc/cmdline 得当前实际启动分区 cur_y
 *   2) 读 U-Boot env 里的 rootfs_part
 *      - 若不一致 → 说明发生过回滚，先把 OTA_BOOT_BACKUP_DIR 里的
 *        zImage / dtb 恢复回 boot 分区，再把 env 对齐到当前分区
 *      - 若一致 → 说明本次启动与 env 一致，只需补齐 backup 与清标志
 *   3) 清零 upgrade_available / bootcount
 */
static int HandleOtaPostUpgradeEnv(sqlite3 *db)
{
    char log_buf[192];
    char cur_y_str[16];
    char other_y_str[16];
    char upgrade_avail_str[16] = {0};
    int  cur_y = 0;
    int  other_y = -1;
    int  env_rootfs_part = 0;
    int  env_known = 0;     /* 是否能读到 rootfs_part */

    /* 0. 门卫：只有 upgrade_available == "1" 才说明本次是 OTA 后的首次启动，
     *    需要做"是否回滚 / 恢复 boot / 恢复 local_version / 对齐 env / 清标志"。
     *    其它情况直接视为"无需处理"。
     */
    if (hb_read_uboot_env_str(OTA_UBOOT_ENV_UPGRADE_AVAIL,
                              upgrade_avail_str, sizeof(upgrade_avail_str)) != 0) {
        /* 读不到 → 可能是 fw_printenv 临时失败，返回 -1 让 ota_env_cleared 保持 false，
         * 下一轮循环重试；避免"首次上电 env 尚未就绪"导致永久跳过。 */
        HubLog(HUB_LOG_WARN, "watchdogd: read upgrade_available failed, retry next round", true, db);
        HubLog(HUB_LOG_WARN, "watchdogd: read upgrade_available failed, retry next round", false, NULL);
        return -1;
    }

    if (strcmp(upgrade_avail_str, "1") != 0) {
        /* upgrade_available 不是 "1"（"0" 或空）：非 OTA 后的启动，
         * 不需要任何回滚检测 / 恢复 / 清标志，返回 0 让上层置 ota_env_cleared = true。 */
        HubLog(HUB_LOG_INFO, "watchdogd: upgrade_available != 1, skip post-ota check", true, db);
        HubLog(HUB_LOG_INFO, "watchdogd: upgrade_available != 1, skip post-ota check", false, NULL);
        return 0;
    }

    /* 1. 当前实际启动分区 */
    if (hb_parse_cmdline_root_part(OTA_PROC_CMDLINE_PATH,
                                   OTA_MMC_DEV_PREFIX, &cur_y) != 0) {
        return -2;
    }

    if (cur_y == OTA_ROOTFS_PART_A) {
        other_y = OTA_ROOTFS_PART_B;
    } else if (cur_y == OTA_ROOTFS_PART_B) {
        other_y = OTA_ROOTFS_PART_A;
    } else {
        HubLog(HUB_LOG_ERROR, "watchdogd: unexpected current root partition", true, db);
        HubLog(HUB_LOG_ERROR, "watchdogd: unexpected current root partition", false, NULL);
        return -3;
    }

    /* 2. 读 U-Boot env 里的 rootfs_part
     *    读不到不当作错误——可能第一次上电、env 里还没有这个 key，
     *    直接跳过"是否回滚"判断，让下面的 setenv 流程兜底。 */
    if (hb_read_uboot_env_int(OTA_UBOOT_ENV_ROOTFS_PART, &env_rootfs_part) == 0) {
        env_known = 1;
    } else {
        HubLog(HUB_LOG_WARN, "watchdogd: rootfs_part env unreadable, skip rollback check", true, db);
        HubLog(HUB_LOG_WARN, "watchdogd: rootfs_part env unreadable, skip rollback check", false, NULL);
    }

    /* 3. 检测到 env 与实际分区不一致 → 回滚发生 → 恢复 boot 分区与本地版本 */
    if (env_known && env_rootfs_part != cur_y) {
        snprintf(log_buf, sizeof(log_buf), "detected rollback: env rootfs_part=%d, running=%d, restore boot & local version", env_rootfs_part, cur_y);
        HubLog(HUB_LOG_WARN, log_buf, true, db);
        HubLog(HUB_LOG_WARN, log_buf, false, NULL);

        if (hb_restore_boot_from_backup() != 0) {
            /* 恢复失败时【不要】改 env，让下次重启继续回滚到当前分区，
             * 下一轮循环也会再次重试恢复，直到成功为止。 */
            HubLog(HUB_LOG_ERROR, "watchdogd: restore boot from backup failed, env unchanged", true, db);
            HubLog(HUB_LOG_ERROR, "watchdogd: restore boot from backup failed, env unchanged", false, NULL);
            return -4;
        }

        if (hb_restore_local_version() != 0) {
            HubLog(HUB_LOG_ERROR, "watchdogd: restore local_version failed, env unchanged", true, db);
            HubLog(HUB_LOG_ERROR, "watchdogd: restore local_version failed, env unchanged", false, NULL);
            return -5;
        }

        HubLog(HUB_LOG_INFO, "watchdogd: boot partition & local version restored from backup", true, db);
        HubLog(HUB_LOG_INFO, "watchdogd: boot partition & local version restored from backup", false, NULL);
    } else if (env_known) {
        HubLog(HUB_LOG_INFO, "watchdogd: rootfs_part env matches running, no restore needed", true, db);
    }

    /* 4. 对齐 env（此时无论是否有回滚，都应和"实际分区"一致） */
    snprintf(cur_y_str, sizeof(cur_y_str), "%d", cur_y);
    snprintf(other_y_str, sizeof(other_y_str), "%d", other_y);

    if (RunFwSetenv(OTA_UBOOT_ENV_ROOTFS_PART, cur_y_str) < 0)
        return -6;
    if (RunFwSetenv(OTA_UBOOT_ENV_ROOTFS_PART_BACKUP, other_y_str) < 0)
        return -7;
    if (RunFwSetenv(OTA_UBOOT_ENV_UPGRADE_AVAIL, "0") < 0)
        return -8;
    if (RunFwSetenv(OTA_UBOOT_ENV_BOOTCOUNT, "0") < 0)
        return -9;

    snprintf(log_buf, sizeof(log_buf), "all alive, sync env: %s=%d, %s=%d, %s=0, %s=0", OTA_UBOOT_ENV_ROOTFS_PART, cur_y,
                                                                                        OTA_UBOOT_ENV_ROOTFS_PART_BACKUP, other_y,
                                                                                        OTA_UBOOT_ENV_UPGRADE_AVAIL,
                                                                                        OTA_UBOOT_ENV_BOOTCOUNT);
    HubLog(HUB_LOG_INFO, log_buf, true, db);
    HubLog(HUB_LOG_INFO, log_buf, false, NULL);

    return 0;
}

int main(void){
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;
    int ret=0;
    struct sigaction sa = {0};
    char cjson_str[CJSON_BUF_LEN], object_name[CJSON_MEMBER_BUF_LEN], action_name[CJSON_MEMBER_BUF_LEN];
    bool cjson_is_ret;
    int param;
    int watchdog_socket_fd;
    struct sockaddr_un socket_addr;
    int socket_addr_len;
    int get_data_flag = 0;
    struct timespec time_now;
    char str[SOCKET_PATH_BUFF_LEN] = {0};
    static bool ota_env_cleared = false;

    HubLog_Init(WATCHDOGD_APPNAME);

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

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll_fd", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    //创建socket
    unlink(WATCHDOGD_SOCKET_PATHNAME);
    watchdog_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (watchdog_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "Failed to create socket", true, db);
        ret = watchdog_socket_fd;
        goto deinit;
    }

    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, WATCHDOGD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);
    //绑定
    ret = bind(watchdog_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，socket文件就会被创建
    if (ret < 0) {
        perror("bind error");
        HubLog(HUB_LOG_ERROR, "Failed to bind socket", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = watchdog_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, watchdog_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    for(int i = 0; i < ARRAYSIZE(heartbeat); i++){
        clock_gettime(CLOCK_MONOTONIC, &heartbeat[i].heartbeat_time);
        heartbeat[i].active = false;
        heartbeat[i].state = HB_STATE_NORMAL;
    }

    while(!g_quit){
        // [新增] 循环内顺便回收子进程，防止僵尸进程
        while (waitpid(-1, NULL, WNOHANG) > 0)
            continue;
        
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 1000);  // 1s per check
        if(nfds < 0)
            continue;
        
        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLIN) {
                if (watchdog_socket_fd == events[i].data.fd) {
                    ret = recvfrom(watchdog_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
                    if(ret <= 0){
                        perror("recvfrom error");
                        HubLog(HUB_LOG_ERROR, "recvfrom error", true, db);
                    } 
                    else {
                        cjson_str[ret] = '\0';
                        get_data_flag = 1;
                    }
                }
            }
        }

        if(get_data_flag) {
            get_data_flag = 0;

            ret = CJson_Parse_Socket(object_name, action_name, &param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
            }
            else if(!cjson_is_ret && strcmp(WATCHDOGD_ACTION_HEARTBEAT, action_name) == 0){
                clock_gettime(CLOCK_MONOTONIC, &time_now); // [新增]
                for(int i = 0; i < ARRAYSIZE(heartbeat); i++){
                    if(heartbeat[i].object_name && strcmp(heartbeat[i].object_name, object_name) == 0){
                        // 首次收到心跳，标记 active 开始监视
                        if (!heartbeat[i].active) {
                            heartbeat[i].active = true;
                            snprintf(str, sizeof(str), "%s first heartbeat, start watch", hb_get_basename(object_name));
                            HubLog(HUB_LOG_INFO, str, true, db);
                        }
                        heartbeat[i].heartbeat_time = time_now; // 更新心跳时间
                        heartbeat[i].state = HB_STATE_NORMAL;   // 收到心跳恢复正常态

                        // snprintf(str, SOCKET_PATH_BUFF_LEN, "%s heartbeat ok", object_name);
                        // str[SOCKET_PATH_BUFF_LEN] = '\0';
                        // HubLog(HUB_LOG_INFO, str, false, NULL);

                        // if(heartbeat[i].socket_path){
                        //     ret = CJson_SocketSend(object_name, action_name, 0, true, watchdog_socket_fd, heartbeat[i].socket_path);
                        //     if(ret < 0)
                        //         HubLog(HUB_LOG_ERROR, "CJson_SocketSend error", true, db);
                        // }
                    }
                }
            }
        }

        // 超时检测与分级重启
        clock_gettime(CLOCK_MONOTONIC, &time_now);
        for(int i = 0; i < ARRAYSIZE(heartbeat); i++){
            // 尚未收到过心跳的进程不参与超时检测
            if (!heartbeat[i].active) {
                continue;
            }

            if (heartbeat[i].state == HB_STATE_NORMAL) {
                // 首次超时：杀死并重新拉起，进入等待 4 倍超时恢复期
                if (time_now.tv_sec - heartbeat[i].heartbeat_time.tv_sec > HEARTBEAT_TIMEOUT_SECONDS) {
                    snprintf(str, sizeof(str), "%s heartbeat stop, kill & restart", hb_get_basename(heartbeat[i].object_name));
                    HubLog(HUB_LOG_WARN, str, true, db);
                    HubLog(HUB_LOG_WARN, str, false, NULL);

                    KillAndRestartTarget(&heartbeat[i], SIGTERM, db);
                    heartbeat[i].recover_start_time = time_now;
                    heartbeat[i].state = HB_STATE_WAIT_SOFT_RESTART;
                }
            } else if (heartbeat[i].state == HB_STATE_WAIT_SOFT_RESTART) {
                // [新增] 超过 4 倍超时仍无心跳：强杀当前进程并重新拉起
                if (time_now.tv_sec - heartbeat[i].recover_start_time.tv_sec > (RESTART_WAIT_MULTIPLIER * HEARTBEAT_TIMEOUT_SECONDS)) {
                    snprintf(str, sizeof(str), "%s 4x timeout no hb, SIGKILL & restart", hb_get_basename(heartbeat[i].object_name));
                    HubLog(HUB_LOG_ERROR, str, true, db);
                    HubLog(HUB_LOG_ERROR, str, false, NULL);

                    KillAndRestartTarget(&heartbeat[i], SIGKILL, db);
                    heartbeat[i].recover_start_time = time_now;
                }
            }

            // if(time_now.tv_sec - heartbeat[i].heartbeat_time.tv_sec > HEARTBEAT_TIMEOUT_SECONDS){
            //     snprintf(str, SOCKET_PATH_BUFF_LEN, "%s heartbeat stop", heartbeat[i].object_name);
            //     HubLog(HUB_LOG_WARN, str, true, db);
            //     HubLog(HUB_LOG_WARN, str, false, NULL);
            //     heartbeat[i].heartbeat_time.tv_sec = time_now.tv_sec;
            // }
        }

        if (!ota_env_cleared && AreAllHeartbeatsAlive(heartbeat, ARRAYSIZE(heartbeat), time_now.tv_sec)) {
            ret = HandleOtaPostUpgradeEnv(db);
            if(!ret)
                ota_env_cleared = true;
        }
    }

deinit:
    g_quit = 1;

    HubLog(HUB_LOG_WARN, "watchdogd exit", false, NULL);
    HubLog(HUB_LOG_WARN, "watchdogd exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    return ret;
}