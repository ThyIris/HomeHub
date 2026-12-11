/* barrier_test.c */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <poll.h>
#include <errno.h>

static int fd;

static void sigio_handler(int sig)
{
    (void)sig;
    /* handler 里别用 printf，write 才是 async-signal-safe */
    write(STDOUT_FILENO, "[SIGIO] event\n", 14);
}

int main(void)
{
    struct sigaction sa = {0};
    struct pollfd pfd;
    int val, flags, ret;

    fd = open("/dev/barrier_detect", O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    /* 1. 装 SIGIO handler */
    sa.sa_handler = sigio_handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGIO, &sa, NULL);

    /* 2. 让驱动把 SIGIO 发给自己，并开启异步通知 */
    fcntl(fd, F_SETOWN, getpid());
    flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | O_ASYNC | O_NONBLOCK);

    pfd.fd = fd;
    pfd.events = POLLIN;

    printf("waiting... (Ctrl-C to quit)\n");
    for (;;) {
        // ret = poll(&pfd, 1, -1);
        // if (ret < 0) {
        //     if (errno == EINTR)      /* 被 SIGIO 打断，重进 poll */
        //         continue;
        //     perror("poll");
        //     break;
        // }

        // if (pfd.revents & POLLIN) {
        //     if (read(fd, &val, sizeof(val)) == sizeof(val))
        //         printf("[POLL] barrier %s (val=%d)\n",
        //                val ? "DETECTED" : "clear", val);
        //     else
        //         perror("read");
        // }
    }

    close(fd);
    return 0;
}