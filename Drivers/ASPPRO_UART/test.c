/* asppro_test.c
 *
 * 用法：
 *   ./asppro_test write XX XX ...   写（hex 字节，驱动自动加 CRC）
 *   ./asppro_test read              阻塞读
 *   ./asppro_test nonblock          非阻塞读
 *   ./asppro_test poll              poll 等待后读
 *   ./asppro_test async             SIGIO 异步通知后读
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <poll.h>

#define DEV "/dev/asppro"

static volatile sig_atomic_t got_sigio;

static void sigio_handler(int sig)
{
    (void)sig;
    got_sigio = 1;
}

static void dump(const unsigned char *buf, int n)
{
    int i;
    for (i = 0; i < n; i++)
        printf("%02X ", buf[i]);
    printf("\n");
}

static int do_write(int argc, char **argv)
{
    int fd, len = 0, n, i;
    unsigned char buf[256];

    if (argc < 3) {
        fprintf(stderr, "usage: %s write XX XX ...\n", argv[0]);
        return 1;
    }

    for (i = 2; i < argc && len < (int)sizeof(buf); i++)
        buf[len++] = (unsigned char)strtoul(argv[i], NULL, 16);

    fd = open(DEV, O_WRONLY);
    if (fd < 0) { perror("open"); return 1; }

    printf("write %d bytes (driver will append 2-byte CRC): ", len);
    dump(buf, len);

    n = write(fd, buf, len);
    if (n < 0) { perror("write"); close(fd); return 1; }

    printf("write returned %d\n", n);
    close(fd);
    return 0;
}

static int do_read_blocking(void)
{
    int fd, n;
    unsigned char buf[256];

    fd = open(DEV, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }

    printf("blocking read, waiting for a frame...\n");
    n = read(fd, buf, sizeof(buf));
    if (n < 0) { perror("read"); close(fd); return 1; }

    printf("read %d bytes (data only, CRC stripped): ", n);
    dump(buf, n);
    close(fd);
    return 0;
}

static int do_read_nonblock(void)
{
    int fd, n;
    unsigned char buf[256];

    fd = open(DEV, O_RDONLY | O_NONBLOCK);
    if (fd < 0) { perror("open"); return 1; }

    printf("non-blocking read...\n");
    n = read(fd, buf, sizeof(buf));
    if (n < 0) {
        printf("read returned %d: %s (EAGAIN means no frame ready)\n",
               n, strerror(errno));
        close(fd);
        return 0;
    }

    printf("read %d bytes: ", n);
    dump(buf, n);
    close(fd);
    return 0;
}

static int do_poll(void)
{
    int fd, n;
    unsigned char buf[256];
    struct pollfd pfd;

    fd = open(DEV, O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }

    pfd.fd = fd;
    pfd.events = POLLIN;
    pfd.revents = 0;

    printf("poll waiting for a frame...\n");
    n = poll(&pfd, 1, -1);
    if (n < 0) { perror("poll"); close(fd); return 1; }

    printf("poll: revents=0x%x\n", pfd.revents);
    if (pfd.revents & POLLIN) {
        n = read(fd, buf, sizeof(buf));
        if (n < 0) {
            printf("read returned %d: %s (may be stolen by another reader)\n",
                   n, strerror(errno));
        } else {
            printf("read %d bytes: ", n);
            dump(buf, n);
        }
    }

    close(fd);
    return 0;
}

static int do_async(void)
{
    int fd, n, flags;
    unsigned char buf[256];
    struct sigaction sa;

    fd = open(DEV, O_RDONLY | O_NONBLOCK);
    if (fd < 0) { perror("open"); return 1; }

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigio_handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGIO, &sa, NULL) < 0) {
        perror("sigaction"); close(fd); return 1;
    }

    if (fcntl(fd, F_SETOWN, getpid()) < 0) {
        perror("F_SETOWN"); close(fd); return 1;
    }

    flags = fcntl(fd, F_GETFL);
    if (fcntl(fd, F_SETFL, flags | O_ASYNC | O_NONBLOCK) < 0) {
        perror("F_SETFL"); close(fd); return 1;
    }

    printf("waiting for SIGIO (send a frame from the module)...\n");
    while (!got_sigio)
        pause();

    printf("got SIGIO, reading...\n");
    n = read(fd, buf, sizeof(buf));
    if (n < 0) {
        printf("read returned %d: %s\n", n, strerror(errno));
    } else {
        printf("read %d bytes: ", n);
        dump(buf, n);
    }

    close(fd);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr,
            "usage: %s {write XX XX ... | read | nonblock | poll | async}\n",
            argv[0]);
        return 1;
    }

    if (!strcmp(argv[1], "write"))    return do_write(argc, argv);
    if (!strcmp(argv[1], "read"))     return do_read_blocking();
    if (!strcmp(argv[1], "nonblock")) return do_read_nonblock();
    if (!strcmp(argv[1], "poll"))     return do_poll();
    if (!strcmp(argv[1], "async"))    return do_async();

    fprintf(stderr, "unknown mode: %s\n", argv[1]);
    return 1;
}