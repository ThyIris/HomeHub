/* mq2_test.c - MQ2 / barrier_detect 驱动测试程序 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>
#include <getopt.h>

#define DEV_PATH "/dev/mq2"

static volatile sig_atomic_t got_sigio;

static void sigio_handler(int sig)
{
    (void)sig;
    got_sigio = 1;
}

static void usage(const char *prog)
{
    fprintf(stderr,
        "Usage: %s [options]\n"
        "  -d <path>     device path (default %s)\n"
        "  -t <0-100>    threshold to set before test\n"
        "  -m <mode>     read | write | poll | fasync  (default read)\n"
        "  -n <count>    iterations for poll/fasync (default 10)\n"
        "  -h            show this help\n"
        "\n"
        "Examples:\n"
        "  %s -m read                       # read one percent value\n"
        "  %s -t 60 -m write                # set threshold to 60%%\n"
        "  %s -t 10 -m poll  -n 10          # poll 10 times (1s apart)\n"
        "  %s -t 10 -m fasync -n 10         # SIGIO notification test\n",
        prog, DEV_PATH, prog, prog, prog, prog);
}

static int set_threshold(int fd, unsigned int threshold)
{
    ssize_t n = write(fd, &threshold, sizeof(threshold));
    if (n != (ssize_t)sizeof(threshold)) {
        perror("write threshold");
        return -1;
    }
    return 0;
}

static int get_percent(int fd, unsigned int *percent)
{
    ssize_t n = read(fd, percent, sizeof(*percent));
    if (n != (ssize_t)sizeof(*percent)) {
        perror("read percent");
        return -1;
    }
    return 0;
}

static int mode_read(int fd)
{
    unsigned int p;
    if (get_percent(fd, &p) < 0)
        return -1;
    printf("percent = %u%%\n", p);
    return 0;
}

static int mode_write(int fd, unsigned int threshold)
{
    if (set_threshold(fd, threshold) < 0)
        return -1;
    printf("threshold set to %u%%\n", threshold);
    return 0;
}

/*
 * 注意：驱动的 poll 是"水平触发"语义——
 * 只要 percent >= threshold 成立，poll 就一直返回可读，
 * 不会因为读了一次就清掉事件。
 * 所以这里每次 poll 之后 sleep(1)，观察 percent 的周期变化。
 */
static int mode_poll(int fd, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        struct pollfd pfd = { .fd = fd, .events = POLLIN };
        unsigned int p;
        int ret;

        ret = poll(&pfd, 1, 3000);
        if (ret < 0) {
            perror("poll");
            return -1;
        }
        if (ret == 0) {
            printf("[%d] poll timeout (percent < threshold)\n", i);
            continue;
        }
        if (pfd.revents & POLLIN) {
            if (get_percent(fd, &p) < 0)
                return -1;
            printf("[%d] poll ready: percent = %u%%\n", i, p);
        }
        sleep(1);
    }
    return 0;
}

/*
 * fasync 测试：F_SETOWN + O_ASYNC，SIGIO 由驱动在
 * percent >= threshold 时通过 kill_fasync() 发出。
 * 注意：条件持续成立时，每个采样周期（500ms）都会收到一次 SIGIO，
 * 这里每次收到后读一次并打印。
 */
static int mode_fasync(int fd, int count)
{
    struct sigaction sa;
    int flags, i;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigio_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGIO, &sa, NULL) < 0) {
        perror("sigaction");
        return -1;
    }

    if (fcntl(fd, F_SETOWN, getpid()) < 0) {
        perror("F_SETOWN");
        return -1;
    }

    flags = fcntl(fd, F_GETFL);
    if (flags < 0) {
        perror("F_GETFL");
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_ASYNC | O_NONBLOCK) < 0) {
        perror("F_SETFL");
        return -1;
    }

    for (i = 0; i < count; i++) {
        unsigned int p;
        int waited = 0;

        while (!got_sigio && waited < 3000) {
            usleep(100 * 1000);
            waited += 100;
        }

        if (!got_sigio) {
            printf("[%d] SIGIO timeout (percent < threshold)\n", i);
            continue;
        }
        got_sigio = 0;

        if (get_percent(fd, &p) < 0)
            return -1;
        printf("[%d] SIGIO: percent = %u%%\n", i, p);
    }
    return 0;
}

int main(int argc, char *argv[])
{
    const char *path = DEV_PATH;
    const char *mode = "read";
    unsigned int threshold = 50;
    int has_threshold = 0;
    int count = 10;
    int opt;
    int fd, ret = 0;

    while ((opt = getopt(argc, argv, "d:t:m:n:h")) != -1) {
        switch (opt) {
        case 'd': path = optarg; break;
        case 't': threshold = (unsigned int)atoi(optarg); has_threshold = 1; break;
        case 'm': mode = optarg; break;
        case 'n': count = atoi(optarg); break;
        case 'h':
        default:
            usage(argv[0]);
            return 1;
        }
    }

    fd = open(path, O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    if (has_threshold) {
        if (mode_write(fd, threshold) < 0) {
            close(fd);
            return 1;
        }
    }

    if (strcmp(mode, "read") == 0) {
        ret = mode_read(fd);
    } else if (strcmp(mode, "write") == 0) {
        if (!has_threshold) {
            fprintf(stderr, "write mode requires -t <0-100>\n");
            ret = -1;
        }
    } else if (strcmp(mode, "poll") == 0) {
        ret = mode_poll(fd, count);
    } else if (strcmp(mode, "fasync") == 0) {
        ret = mode_fasync(fd, count);
    } else {
        fprintf(stderr, "unknown mode: %s\n", mode);
        ret = -1;
    }

    close(fd);
    return ret < 0 ? 1 : 0;
}