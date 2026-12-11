// fb_reset.c
// 按你指定的参数复位 /dev/fb0 和 /dev/fb1
// 编译: arm-linux-gnueabihf-gcc -O2 -Wall -o fb_reset fb_reset.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>

#ifndef MXCFB_SET_GBL_ALPHA
struct mxcfb_gbl_alpha { int enable; int alpha; };
#define MXCFB_SET_GBL_ALPHA _IOW('F', 0x21, struct mxcfb_gbl_alpha)
#endif

/* ============ 在这里改你要的参数 ============ */
struct target {
    const char *path;
    unsigned xres, yres;
    unsigned bpp;
    unsigned r_len, r_off;
    unsigned g_len, g_off;
    unsigned b_len, b_off;
    unsigned a_len, a_off;
};

static struct target targets[] = {
    /* fb0: 1024x600, 32bpp ARGB8888 */
    { "/dev/fb0", 1024, 600, 32,  8,16, 8,8, 8,0, 8,24 },
    /* fb1: 1024x600, 32bpp ARGB8888 */
    { "/dev/fb1", 1024, 600, 32,  8,16, 8,8, 8,0, 8,24 },
};
#define NTARGETS (sizeof(targets)/sizeof(targets[0]))
/* =========================================== */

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

static int clear_black(int fd, const char *tag)
{
    struct fb_fix_screeninfo f;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &f) < 0) return -1;
    if (f.smem_len == 0) return 0;
    void *p = mmap(NULL, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) return -1;
    memset(p, 0, f.smem_len);
    munmap(p, f.smem_len);
    printf("  [+] %s cleared (%u bytes)\n", tag, f.smem_len);
    return 0;
}

static int apply_target(int fd, const struct target *t)
{
    struct fb_var_screeninfo v;
    if (get_var(fd, &v) < 0) return -1;

    v.xres           = t->xres;
    v.yres           = t->yres;
    v.xres_virtual   = t->xres;
    v.yres_virtual   = t->yres;
    v.xoffset        = 0;
    v.yoffset        = 0;
    v.bits_per_pixel = t->bpp;

    v.red.length   = t->r_len;  v.red.offset   = t->r_off;
    v.green.length = t->g_len;  v.green.offset = t->g_off;
    v.blue.length  = t->b_len;  v.blue.offset  = t->b_off;
    v.transp.length= t->a_len;  v.transp.offset= t->a_off;

    if (put_var(fd, &v, t->path) < 0) {
        printf("  [!] PUT 被拒绝，回读实际值:\n");
        if (get_var(fd, &v) == 0) dump_var(t->path, &v);
        return -1;
    }

    if (get_var(fd, &v) == 0) dump_var(t->path, &v);
    return 0;
}

int main(void)
{
    int fds[NTARGETS];
    int ok = 1;

    printf("=== fb_reset (%u targets) ===\n", (unsigned)NTARGETS);

    for (unsigned i = 0; i < NTARGETS; i++) {
        fds[i] = open_fb(targets[i].path);
        if (fds[i] < 0) { ok = 0; continue; }
        struct fb_var_screeninfo v;
        if (get_var(fds[i], &v) == 0) dump_var(targets[i].path, &v);
    }

    printf("[*] blanking all...\n");
    for (unsigned i = 0; i < NTARGETS; i++)
        if (fds[i] >= 0) blank_fd(fds[i], FB_BLANK_POWERDOWN, targets[i].path);
    usleep(300000);

    printf("[*] applying target geometry...\n");
    for (unsigned i = 0; i < NTARGETS; i++)
        if (fds[i] >= 0) apply_target(fds[i], &targets[i]);

    printf("[*] resetting gbl alpha...\n");
    for (unsigned i = 0; i < NTARGETS; i++)
        if (fds[i] >= 0) set_gbl_alpha(fds[i], 1, 255, targets[i].path);

    printf("[*] unblanking...\n");
    for (unsigned i = 0; i < NTARGETS; i++) {
        if (fds[i] >= 0) {
            blank_fd(fds[i], FB_BLANK_UNBLANK, targets[i].path);
            usleep(100000);
        }
    }

    printf("[*] clearing...\n");
    for (unsigned i = 0; i < NTARGETS; i++)
        if (fds[i] >= 0) clear_black(fds[i], targets[i].path);

    printf("[*] final var:\n");
    for (unsigned i = 0; i < NTARGETS; i++) {
        struct fb_var_screeninfo v;
        if (fds[i] >= 0 && get_var(fds[i], &v) == 0)
            dump_var(targets[i].path, &v);
    }

    for (unsigned i = 0; i < NTARGETS; i++)
        if (fds[i] >= 0) close(fds[i]);

    printf("=== done (ok=%d) ===\n", ok);
    return ok ? 0 : 1;
}
