// fbfill_alpha.c
// 编译: arm-linux-gnueabihf-gcc -O2 -o fbfill_alpha fbfill_alpha.c
// 用法: ./fbfill_alpha [fb设备] [间隔秒数] [alpha:0-255] [中心框比例:0.0-1.0,默认0整屏] [固定色号:-1循环或0..7]
// 示例:
//   ./fbfill_alpha /dev/fb0 2 255 &
//   echo 0 > /sys/class/graphics/fb1/blank
//   ./fbfill_alpha /dev/fb1 2 0 0.5 0

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>

static volatile sig_atomic_t g_stop = 0;
static void on_sigint(int sig) { (void)sig; g_stop = 1; }

static const struct { const char *name; unsigned char r, g, b; } colors[] = {
    {"Red",     255,   0,   0},
    {"Green",     0, 255,   0},
    {"Blue",      0,   0, 255},
    {"White",   255, 255, 255},
    {"Yellow",  255, 255,   0},
    {"Cyan",      0, 255, 255},
    {"Magenta", 255,   0, 255},
    {"Black",     0,   0,   0},
};
#define NCOLORS (sizeof(colors)/sizeof(colors[0]))

static unsigned int make_pixel(unsigned char r, unsigned char g, unsigned char b,
                               unsigned char a, int bpp, const struct fb_var_screeninfo *vinfo)
{
    switch (bpp) {
    case 16: /* RGB565 */
        return ((unsigned)(r >> 3) << 11) |
               ((unsigned)(g >> 2) << 5)  |
               ((unsigned)(b >> 3));
    case 24: /* RGB888 */
        return ((unsigned)r << 16) | ((unsigned)g << 8) | (unsigned)b;
    case 32: {
        unsigned int ro = vinfo->red.offset;
        unsigned int go = vinfo->green.offset;
        unsigned int bo = vinfo->blue.offset;
        unsigned int ao = (vinfo->transp.length > 0) ? vinfo->transp.offset : 24;
        return ((unsigned int)a << ao) |
               ((unsigned int)r << ro) |
               ((unsigned int)g << go) |
               ((unsigned int)b << bo);
    }
    default:
        return 0;
    }
}

int main(int argc, char *argv[])
{
    const char *fbdev = (argc > 1) ? argv[1] : "/dev/fb0";
    int interval = (argc > 2) ? atoi(argv[2]) : 3;
    int alpha_in = (argc > 3) ? atoi(argv[3]) : 255;
    double box_ratio = (argc > 4) ? atof(argv[4]) : 0.0;
    int fixed_color = (argc > 5) ? atoi(argv[5]) : -1;

    if (interval <= 0) interval = 3;
    if (alpha_in < 0) alpha_in = 0;
    if (alpha_in > 255) alpha_in = 255;
    if (box_ratio < 0.0) box_ratio = 0.0;
    if (box_ratio >= 1.0) box_ratio = 0.0;
    unsigned char alpha = (unsigned char)alpha_in;

    signal(SIGINT, on_sigint);
    signal(SIGTERM, on_sigint);

    int fd = open(fbdev, O_RDWR);
    if (fd < 0) { perror("open fb"); return 1; }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) { perror("FBIOGET_VSCREENINFO"); close(fd); return 1; }
    if (ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0) { perror("FBIOGET_FSCREENINFO"); close(fd); return 1; }

    int bpp = vinfo.bits_per_pixel;
    size_t screensize = finfo.smem_len;
    size_t bytes_per_pixel = bpp / 8;

    if (bytes_per_pixel < 2 || bytes_per_pixel > 4) {
        fprintf(stderr, "unsupported bpp: %d\n", bpp);
        close(fd);
        return 1;
    }

    unsigned char *fbp = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fbp == MAP_FAILED) { perror("mmap"); close(fd); return 1; }

    unsigned long xres = vinfo.xres;
    unsigned long yres = vinfo.yres;
    unsigned long line_length = finfo.line_length;
    unsigned long xoff = vinfo.xoffset;
    unsigned long yoff = vinfo.yoffset;

    unsigned long x0 = 0, x1 = xres, y0 = 0, y1 = yres;
    if (box_ratio > 0.0) {
        unsigned long bw = (unsigned long)(xres * box_ratio);
        unsigned long bh = (unsigned long)(yres * box_ratio);
        x0 = (xres - bw) / 2;
        x1 = x0 + bw;
        y0 = (yres - bh) / 2;
        y1 = y0 + bh;
    }

    printf("fb=%s %lux%lu bpp=%d alpha=%u (0x%02X) transp_off=%u box=[%lu..%lu, %lu..%lu]\n",
           fbdev, xres, yres, bpp, alpha, alpha, vinfo.transp.offset, x0, x1, y0, y1);
    fflush(stdout);

    unsigned long idx = (fixed_color >= 0 && fixed_color < (int)NCOLORS) ? (unsigned long)fixed_color : 0;
    while (!g_stop) {
        unsigned char r = colors[idx].r;
        unsigned char g = colors[idx].g;
        unsigned char b = colors[idx].b;
        unsigned int px = make_pixel(r, g, b, alpha, bpp, &vinfo);

        unsigned char *base = fbp + (yoff * line_length) + (xoff * bytes_per_pixel);

        for (unsigned long y = y0; y < y1; y++) {
            unsigned char *row = base + y * line_length;
            if (bytes_per_pixel == 2) {
                unsigned short *p = (unsigned short *)row;
                unsigned short v = (unsigned short)px;
                for (unsigned long x = x0; x < x1; x++) p[x] = v;
            } else if (bytes_per_pixel == 3) {
                for (unsigned long x = x0; x < x1; x++) {
                    row[x*3 + 0] = (unsigned char)(px        & 0xFF);
                    row[x*3 + 1] = (unsigned char)((px >> 8) & 0xFF);
                    row[x*3 + 2] = (unsigned char)((px >> 16)& 0xFF);
                }
            } else {
                unsigned int *p = (unsigned int *)row;
                for (unsigned long x = x0; x < x1; x++) p[x] = px;
            }
        }

        /* 触发 pan/刷新以促使驱动同步当前帧缓冲状态 */
        ioctl(fd, FBIOPAN_DISPLAY, &vinfo);

        if (fixed_color < 0)
            idx = (idx + 1) % NCOLORS;

        for (int t = 0; t < interval && !g_stop; t++) sleep(1);
    }

    printf("Exit.\n");
    munmap(fbp, screensize);
    close(fd);
    return 0;
}
