// beep_test.c
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <errno.h>

#define BEEP_IOC_MAGIC  'x'

// 无参数命令，使用 _IO
#define CMD_BEEP_RING          _IO(BEEP_IOC_MAGIC, 0)

// 传递 unsigned long 类型的值，使用 _IOW。注意第三个参数是类型，不是变量名
#define CMD_SET_INTERVAL_MS    _IOW(BEEP_IOC_MAGIC, 1, unsigned long)

#define CMD_SET_TIMES          _IOW(BEEP_IOC_MAGIC, 2, unsigned long)

int main(int argc, char **argv)
{
    int interval = (argc > 1) ? atoi(argv[1]) : 500;   // 100 ~ 60000
    int times    = (argc > 2) ? atoi(argv[2]) : 3;     // 0 ~ 5

    int fd = open("/dev/beep", O_RDWR);
    if (fd < 0) { perror("open"); return 1; }

    if (ioctl(fd, CMD_SET_INTERVAL_MS, interval) < 0)
        perror("SET_INTERVAL_MS");
    if (ioctl(fd, CMD_SET_TIMES, times) < 0)
        perror("SET_TIMES");

    printf("ring: interval=%dms, times=%d\n", interval, times);
    if (ioctl(fd, CMD_BEEP_RING, 0) < 0)
        perror("BEEP_RING");

    struct pollfd pfd = { .fd = fd, .events = POLLOUT };
    int ret = poll(&pfd, 1, 30 * 1000);               // 最多等 30 秒
    if (ret < 0)              perror("poll");
    else if (ret == 0)        printf("poll timeout\n");
    else                      printf("done, revents=0x%x\n", pfd.revents);

    close(fd);
    return 0;
}