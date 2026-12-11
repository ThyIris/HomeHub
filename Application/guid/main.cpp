#include "widget.h"
#include <QApplication>

#include "../common/hub.h"
#include "../common/shm.h"
#include "../common/hub_log.h"

sqlite3 *db = NULL;
struct sockaddr_un socket_addr = {0};
int guid_socket_fd = -1;
SensorData_t *sensor_data_shared;

#ifndef MXCFB_SET_GBL_ALPHA
struct mxcfb_gbl_alpha { int enable; int alpha; };
#define MXCFB_SET_GBL_ALPHA _IOW('F', 0x21, struct mxcfb_gbl_alpha)
#endif

// ===== fb_reset：复位 fb0/fb1，抢在 QApplication 之前调用 =====
namespace {

struct fb_target {
    const char *path;
    unsigned xres, yres;
    unsigned bpp;
    unsigned r_len, r_off;
    unsigned g_len, g_off;
    unsigned b_len, b_off;
    unsigned a_len, a_off;
};

static const struct fb_target g_targets[] = {
    /* fb0: 1024x600, 32bpp ARGB8888 */
    { "/dev/fb0", 1024, 600, 32,  8,16, 8,8, 8,0, 8,24 },
    /* fb1: 1024x600, 32bpp 请求；驱动实际会回退 16bpp，
     *      但 PUT 流程本身触发 fb_info 重初始化，正是我们要的副作用 */
    { "/dev/fb1", 1024, 600, 32,  8,16, 8,8, 8,0, 8,24 },
    };
#define N_TARGETS (sizeof(g_targets)/sizeof(g_targets[0]))

void fb_dump_var(const char *tag, const struct fb_var_screeninfo *v)
{
    // printf("  %-3s: %ux%u (virt %ux%u) bpp=%u xoff=%u yoff=%u "
    //        "R(%u@%u) G(%u@%u) B(%u@%u) A(%u@%u)\n",
    //        tag, v->xres, v->yres, v->xres_virtual, v->yres_virtual,
    //        v->bits_per_pixel, v->xoffset, v->yoffset,
    //        v->red.length,   v->red.offset,
    //        v->green.length, v->green.offset,
    //        v->blue.length,  v->blue.offset,
    //        v->transp.length, v->transp.offset);
}

int fb_get_var(int fd, struct fb_var_screeninfo *v)
{
    if (ioctl(fd, FBIOGET_VSCREENINFO, v) < 0) {
        fprintf(stderr, "[fb_reset] FBIOGET_VSCREENINFO: %s\n", strerror(errno));
        return -1;
    }
    return 0;
}

void fb_blank_fd(int fd, int level)
{
    ioctl(fd, FBIOBLANK, level);
}

void fb_set_gbl_alpha(int fd)
{
    /* i.MX6ULL 的 LCDIF 通常不支持 IPU 系的这个 ioctl，失败忽略 */
    struct mxcfb_gbl_alpha ga = { 1, 255 };
    (void)ioctl(fd, MXCFB_SET_GBL_ALPHA, &ga);
}

void fb_clear_black(int fd)
{
    struct fb_fix_screeninfo f;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &f) < 0) return;
    if (f.smem_len == 0) return;
    void *p = mmap(NULL, f.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) return;
    memset(p, 0, f.smem_len);
    munmap(p, f.smem_len);
}

int fb_apply_target(int fd, const struct fb_target *t)
{
    struct fb_var_screeninfo v;
    if (fb_get_var(fd, &v) < 0) return -1;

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

    if (ioctl(fd, FBIOPUT_VSCREENINFO, &v) < 0) {
        fprintf(stderr, "[fb_reset] %s FBIOPUT_VSCREENINFO: %s\n",
                t->path, strerror(errno));
        if (fb_get_var(fd, &v) == 0) fb_dump_var(t->path, &v);
        return -1;
    }
    if (fb_get_var(fd, &v) == 0) fb_dump_var(t->path, &v);
    return 0;
}

int fb_reset(void)
{
    int fds[N_TARGETS];
    int ok = 1;

    // printf("=== fb_reset (%u targets) ===\n", (unsigned)N_TARGETS);

    for (unsigned i = 0; i < N_TARGETS; i++) {
        fds[i] = open(g_targets[i].path, O_RDWR);
        if (fds[i] < 0) {
            fprintf(stderr, "[fb_reset] open %s: %s\n",
                    g_targets[i].path, strerror(errno));
            ok = 0;
            continue;
        }
        struct fb_var_screeninfo v;
        if (fb_get_var(fds[i], &v) == 0) fb_dump_var(g_targets[i].path, &v);
    }

    // printf("[fb_reset] blanking all...\n");
    for (unsigned i = 0; i < N_TARGETS; i++)
        if (fds[i] >= 0) fb_blank_fd(fds[i], FB_BLANK_POWERDOWN);
    usleep(300000);

    // printf("[fb_reset] applying target geometry...\n");
    for (unsigned i = 0; i < N_TARGETS; i++)
        if (fds[i] >= 0 && fb_apply_target(fds[i], &g_targets[i]) < 0)
            ok = 0;

    for (unsigned i = 0; i < N_TARGETS; i++)
        if (fds[i] >= 0) fb_set_gbl_alpha(fds[i]);

    // printf("[fb_reset] unblanking...\n");
    for (unsigned i = 0; i < N_TARGETS; i++) {
        if (fds[i] >= 0) {
            fb_blank_fd(fds[i], FB_BLANK_UNBLANK);
            usleep(100000);
        }
    }

    for (unsigned i = 0; i < N_TARGETS; i++)
        if (fds[i] >= 0) fb_clear_black(fds[i]);

    // printf("[fb_reset] final var:\n");
    for (unsigned i = 0; i < N_TARGETS; i++) {
        struct fb_var_screeninfo v;
        if (fds[i] >= 0 && fb_get_var(fds[i], &v) == 0)
            fb_dump_var(g_targets[i].path, &v);
    }

    for (unsigned i = 0; i < N_TARGETS; i++)
        if (fds[i] >= 0) close(fds[i]);

    // printf("=== fb_reset done (ok=%d) ===\n", ok);
    return ok ? 0 : 1;
}

} // namespace

static void QuitSignal_Handler(int sig){
    if(guid_socket_fd >= 0)
        close(guid_socket_fd);

    Shm_Detach(sensor_data_shared, sizeof(SensorData_t));
    HubLog(HUB_LOG_WARN, "guid exit", false, NULL);
    HubLog(HUB_LOG_WARN, "guid exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    fb_reset();
    exit(-1);
}

int main(int argc, char *argv[])
{
    ::sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出

    fb_reset();

    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    qputenv("QML_DISABLE_DISTANCEFIELD", QByteArray("1"));

    QApplication a(argc, argv);

    int ret;
    struct sigaction sa = {0};

    HubLog_Init(GUID_APPNAME);

    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
    }

    sa.sa_handler = QuitSignal_Handler;
    sa.sa_flags = 0;
    ret = sigaction(SIGINT, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        QuitSignal_Handler(0);
    }
    ret = sigaction(SIGTERM, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        QuitSignal_Handler(0);
    }

    //如果套接字文件存在，删除套接字文件
    unlink(GUID_SOCKET_PATHNAME);
    //创建 hubcore socket
    guid_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (guid_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "creat socket", true, db);
        ret = guid_socket_fd;
    }
    //初始化信息
    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, GUID_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);    //server.socket此时还不存在

    //绑定
    ret = bind(guid_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，server.socket这个文件就会被创建
    if (ret < 0) {
        perror("bind error");
        HubLog(HUB_LOG_ERROR, "bind socket", true, db);
    }

    sensor_data_shared = (SensorData_t *)Shm_Attach(SENSOR_DATA_SHM_NAME, sizeof(SensorData_t));
    if (!sensor_data_shared) {
        HubLog(HUB_LOG_ERROR, "Failed to attach shared memory", true, db);
    }

    Widget w;
    w.show();

    return QApplication::exec();
}