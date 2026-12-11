#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <syslog.h>

#define WDT_DEV         "/dev/watchdog"
#define FEED_INTERVAL   2                     /* 秒，超时 120s 时余量 60 次 */
#define PIDFILE         "/var/run/wdt_feed.pid"

static volatile sig_atomic_t g_stop = 0;
static int g_fd = -1;

static void on_signal(int sig) { (void)sig; g_stop = 1; }

/* 让本进程极不易被 OOM killer 选中 */
static void set_oom_protect(void)
{
    int fd = open("/proc/self/oom_score_adj", O_WRONLY);
    if (fd < 0) return;
    const char *v = "-1000";
    if (write(fd, v, strlen(v)) < 0) { /* ignore */ }
    close(fd);
}

static void write_pidfile(void)
{
    int fd = open(PIDFILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;
    char buf[32];
    int n = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
    if (write(fd, buf, (size_t)n) < 0) { /* ignore */ }
    close(fd);
}

static void remove_pidfile(void) { unlink(PIDFILE); }

/* 标准双 fork 守护化 */
static int daemonize(void)
{
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid > 0) _exit(0);

    setsid();

    pid = fork();
    if (pid < 0) return -1;
    if (pid > 0) _exit(0);

    chdir("/");

    int fd = open("/dev/null", O_RDWR);
    if (fd >= 0) {
        dup2(fd, 0); dup2(fd, 1); dup2(fd, 2);
        if (fd > 2) close(fd);
    }
    return 0;
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "Usage: %s [-f]\n"
            "  -f, --foreground   run in foreground (for debugging)\n",
            prog);
}

int main(int argc, char *argv[])
{
    int foreground = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-f") || !strcmp(argv[i], "--foreground")) {
            foreground = 1;
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 1;
        }
    }

    /* 没有看门狗设备就静默成功退出，避免影响启动流程 */
    struct stat st;
    if (stat(WDT_DEV, &st) != 0) {
        if (foreground) fprintf(stderr, "%s not found, nothing to feed\n", WDT_DEV);
        return 0;
    }

    if (!foreground) {
        if (daemonize() != 0) return 1;
    }

    openlog("wdt_feed", LOG_PID, LOG_DAEMON);

    /* 关键：OOM 保护 + 内存锁定（防止被 reclaim 后重新从 rootfs 读 page） */
    set_oom_protect();
    if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0 && foreground) {
        fprintf(stderr, "mlockall: %s (ignored)\n", strerror(errno));
    }

    /* 信号 */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGHUP,  &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    /* 打开设备：先 WRONLY，失败再试 RDWR（个别驱动只支持 RDWR） */
    g_fd = open(WDT_DEV, O_WRONLY);
    if (g_fd < 0) g_fd = open(WDT_DEV, O_RDWR);
    if (g_fd < 0) {
        syslog(LOG_ERR, "open %s failed: %s", WDT_DEV, strerror(errno));
        if (foreground) perror("open watchdog");
        return 1;
    }

    write_pidfile();
    syslog(LOG_INFO, "started, pid=%d, interval=%ds", (int)getpid(), FEED_INTERVAL);

    /* 主循环 */
    while (!g_stop) {
        ssize_t n = write(g_fd, "1", 1);
        if (n != 1) {
            if (n < 0 && errno == EINTR) continue;     /* 被信号打断，重试 */
            syslog(LOG_WARNING, "write watchdog failed: %s", strerror(errno));
            /* 不退出，下一轮继续尝试喂 */
        }

        /* 分段 sleep，保证收到 SIGTERM 能立刻退出 */
        for (int i = 0; i < FEED_INTERVAL * 10 && !g_stop; i++) {
            usleep(100 * 1000);
        }
    }

    /* 优雅关闭：写 'V' 是 magic close 字符。
     * - 若驱动没开 nowayout：close 后看门狗停
     * - 若开了 nowayout：只有 magic close 才能停，否则 close 会触发复位
     *   所以无论哪种情况，退出前一定要写 'V'。 */
    if (g_fd >= 0) {
        if (write(g_fd, "V", 1) < 0) {
            syslog(LOG_WARNING, "magic close write failed: %s", strerror(errno));
        }
        close(g_fd);
    }
    remove_pidfile();
    syslog(LOG_INFO, "stopped");
    closelog();
    return 0;
}
