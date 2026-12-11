// fb_reset.c
// 同时复位 /dev/fb0 和 /dev/fb1，修复 overlay 退出后状态残留
// 编译: arm-linux-gnueabihf-gcc -O2 -Wall -o fb_reset fb_reset.c
// 用法: ./fb_reset [fb0路径] [fb1路径]   默认 /dev/fb0 /dev/fb1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>

/* NXP mxcfb 的全局 alpha ioctl（若 sysroot 里有 linux/mxcfb.h 会自动用它的） */
#ifndef MXCFB_SET_GBL_ALPHA
struct mxcfb_gbl_alpha { int enable; int alpha; };
#define MXCFB_SET_GBL_ALPHA _IOW('F', 0x21, struct mxcfb_gbl_alpha)
#endif

static void dump_var(const char *tag, const struct fb_var_screeninfo *v)
{
    printf("  %-3s: %ux%u (virt %ux%u) bpp=%u xoff=%u yoff=%u "
           "R(%u@%u) G(%u@%u) B(%u@%u) A(%u@%u)\n",
           tag, v->xres, v->yres, v->xres_virtual, v->yres_virtual,
           v->bits_per_pixel, v->xoffset, v->yoffset,
           v->red.length,   v->red.offset,
           v->green.length, v->green.offset,
           v->blue.length,  v->blue.offset,
           v->transp.length, v->transp.offset);
}

static int open_fb(const char *dev)
{
    int fd = open(dev, O_RDWR);
    if (fd < 0) fprintf(stderr, "[!] open %s: %s\n", dev, strerror(errno));
    return fd;
}

static int get_var(int fd, struct fb_var_screeninfo *v)
{
    if (ioctl(fd, FBIOGET_VSCREENINFO, v) < 0) {
        fprintf(stderr, "[!] FBIOGET_VSCREENINFO: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

static int put_var(int fd, struct fb_var_screeninfo *v, const char *tag)
{
    if (ioctl(fd, FBIOPUT_VSCREENINFO, v) < 0) {
        fprintf(stderr, "[!] %s FBIOPUT_VSCREENINFO: %s\n", tag, strerror(errno));
        return -1;
    }
    printf("  [+] %s FBIOPUT_VSCREENINFO ok\n", tag);
    return 0;
}

static int blank_fd(int fd, int level, const char *tag)
{
    if (ioctl(fd, FBIOBLANK, level) < 0) {
        fprintf(stderr, "[!] %s FBIOBLANK(%d): %s\n", tag, level, strerror(errno));
        return -1;
    }
    printf("  [+] %s FBIOBLANK(%d) ok\n", tag, level);
    return 0;
}

static int set_gbl_alpha(int fd, int enable, int alpha, const char *tag)
{
    struct mxcfb_gbl_alpha ga = { enable, alpha };
    if (ioctl(fd, MXCFB_SET_GBL_ALPHA, &ga) < 0) {
        fprintf(stderr, "[!] %s MXCFB_SET_GBL_ALPHA: %s\n", tag, strerror(errno));
        return -1;
    }
    printf("  [+] %s MXCFB_SET_GBL_ALPHA(enable=%d, alpha=%d) ok\n",
           tag, enable, alpha);
    return 0;
}

/* 清成黑色；对任何像素格式而言黑色都是 0，直接 memset 最稳 */
static int clear_black(int fd, const char *tag)
{
    struct fb_fix_screeninfo f;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &f) < 0) {
        fprintf(stderr, "[!] %s FBIOGET_FSCREENINFO: %s\n", tag, strerror(errno));
        return -1;
    }
    if (f.smem_len == 0) {
        printf("  [!] %s smem_len=0, skip clear\n", tag);
        return 0;
    }
    void *p = mmap(NULL, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) {
        fprintf(stderr, "[!] %s mmap: %s\n", tag, strerror(errno));
        return -1;
    }
    memset(p, 0, f.smem_len);
    munmap(p, f.smem_len);
    printf("  [+] %s cleared to black (%u bytes)\n", tag, f.smem_len);
    return 0;
}

int main(int argc, char **argv)
{
    const char *dev0 = (argc > 1) ? argv[1] : "/dev/fb0";
    const char *dev1 = (argc > 2) ? argv[2] : "/dev/fb1";

    printf("=== fb_reset: %s + %s ===\n", dev0, dev1);

    int fd0 = open_fb(dev0);
    int fd1 = open_fb(dev1);
    if (fd0 < 0 || fd1 < 0) {
        if (fd0 >= 0) close(fd0);
        if (fd1 >= 0) close(fd1);
        return 1;
    }

    struct fb_var_screeninfo v0, v1;
    if (get_var(fd0, &v0) < 0 || get_var(fd1, &v1) < 0) {
        close(fd0); close(fd1);
        return 1;
    }

    printf("[*] current var:\n");
    dump_var("fb0", &v0);
    dump_var("fb1", &v1);

    /* 1) 先停显示：让 LCDIF 停下来，后续 overlay 使能才不会被"运行中切换"搞偏移 */
    printf("[*] stopping displays...\n");
    blank_fd(fd0, FB_BLANK_POWERDOWN, "fb0");
    blank_fd(fd1, FB_BLANK_POWERDOWN, "fb1");
    usleep(300000);

    /* 2) 复位 fb0 几何：offset 归零，virtual 回到 visible，去掉上次 pan 的痕迹 */
    printf("[*] resetting fb0 geometry...\n");
    v0.xoffset = 0;
    v0.yoffset = 0;
    v0.xres_virtual = v0.xres;
    v0.yres_virtual = v0.yres;
    put_var(fd0, &v0, "fb0");

    /* 3) 用 fb0 做基准，强制把 fb1 的分辨率/像素格式对齐，覆盖残留旧参数 */
    printf("[*] resetting fb1 var from fb0 reference...\n");
    v1.xres          = v0.xres;
    v1.yres          = v0.yres;
    v1.xres_virtual  = v0.xres;
    v1.yres_virtual  = v0.yres;
    v1.xoffset       = 0;
    v1.yoffset       = 0;
    v1.bits_per_pixel = v0.bits_per_pixel;
    v1.red    = v0.red;
    v1.green  = v0.green;
    v1.blue   = v0.blue;
    v1.transp = v0.transp;
    put_var(fd1, &v1, "fb1");

    /* 4) fb1 全局 alpha：使能 + 不透明，清掉上次透明窗口留下的半透明状态 */
    printf("[*] resetting fb1 global alpha...\n");
    set_gbl_alpha(fd1, 1, 255, "fb1");

    /* 5) 按先 fb0 后 fb1 的顺序重新使能 */
    printf("[*] re-enabling displays...\n");
    blank_fd(fd0, FB_BLANK_UNBLANK, "fb0");
    usleep(100000);
    blank_fd(fd1, FB_BLANK_UNBLANK, "fb1");

    /* 6) 两个都清黑，让起始画面干净 */
    printf("[*] clearing to black...\n");
    clear_black(fd0, "fb0");
    clear_black(fd1, "fb1");

    /* 7) 回读最终状态，确认驱动接受了设置 */
    printf("[*] final var:\n");
    if (get_var(fd0, &v0) == 0) dump_var("fb0", &v0);
    if (get_var(fd1, &v1) == 0) dump_var("fb1", &v1);

    printf("=== done ===\n");
    close(fd0);
    close(fd1);
    return 0;
}
