// bl_test.c
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    unsigned long duty;
    int fd;

    if (argc != 2) {
        fprintf(stderr, "usage: %s <0-100>\n", argv[0]);
        return 1;
    }

    duty = strtoul(argv[1], NULL, 10);
    if (duty > 100) {
        fprintf(stderr, "duty must be 0-100\n");
        return 1;
    }

    fd = open("/dev/backlight", O_WRONLY);
    if (fd < 0) {
        perror("open /dev/backlight");
        return 1;
    }

    if (write(fd, &duty, sizeof(duty)) != sizeof(duty)) {
        perror("write");
        close(fd);
        return 1;
    }

    close(fd);
    printf("duty = %lu%%\n", duty);
    return 0;
}