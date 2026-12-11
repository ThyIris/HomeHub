#include "fork_exec.h"

static const char *get_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? (slash + 1) : path;
}

/* 读取 /proc/<pid>/stat 中的进程状态字符（如 'R', 'S', 'Z'） */
static char get_proc_state(const char *pid_str) {
    char path[256];
    snprintf(path, sizeof(path), "/proc/%s/stat", pid_str);

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        return '\0';
    }

    char buf[1024];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) {
        return '\0';
    }
    buf[n] = '\0';

    /* comm 可能包含空格和括号，状态字符紧跟在最后一个 ')' 之后 */
    char *rparen = strrchr(buf, ')');
    if (!rparen) {
        return '\0';
    }

    char *p = rparen + 1;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return *p ? *p : '\0';
}

/* 优先通过 /proc/<pid>/cmdline 的 argv[0] 匹配，读不到时回退到 /proc/<pid>/comm */
static bool match_process_name(const char *pid_str, const char *target_base) {
    char path[256];
    char buf[512];

    snprintf(path, sizeof(path), "/proc/%s/cmdline", pid_str);
    int fd = open(path, O_RDONLY);
    if (fd >= 0) {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        if (n > 0) {
            buf[n] = '\0';
            /* cmdline 中参数以 '\0' 分隔，第一段通常是 argv[0] */
            const char *argv0_base = get_basename(buf);
            // printf("fork_exe: argv0_base: %s, target_base: %s\n", argv0_base, target_base);
            if (strcmp(argv0_base, target_base) == 0) {
                return true;
            }
            // printf("match failed\r\n");
            return false;
        }
    }

    // /* 内核线程或刚启动/正在退出的进程 cmdline 可能为空，回退检查 comm */
    // snprintf(path, sizeof(path), "/proc/%s/comm", pid_str);
    // fd = open(path, O_RDONLY);
    // if (fd >= 0) {
    //     ssize_t n = read(fd, buf, sizeof(buf) - 1);
    //     close(fd);
    //     if (n > 0) {
    //         buf[n] = '\0';
    //         char *nl = strchr(buf, '\n');
    //         if (nl) {
    //             *nl = '\0';
    //         }
    //         /* Linux comm 最多 15 字节，做截断兼容 */
    //         char truncated[16];
    //         snprintf(truncated, sizeof(truncated), "%.15s", target_base);
    //         if (strcmp(buf, truncated) == 0) {
    //             return true;
    //         }
    //     }
    // }

    return false;
}

bool IsProcessRunning(const char *exe_name) {
    if (!exe_name || exe_name[0] == '\0') {
        return false;
    }

    const char *target_base = get_basename(exe_name);
    pid_t self_pid = getpid();

    DIR *dir = opendir("/proc");
    if (!dir) {
        perror("opendir /proc");
        return false;
    }

    bool found = false;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        /* 仅检查纯数字目录（PID） */
        bool is_pid = true;
        for (const char *p = entry->d_name; *p; p++) {
            if (!isdigit((unsigned char)*p)) {
                is_pid = false;
                break;
            }
        }
        if (!is_pid) {
            continue;
        }

        pid_t pid = (pid_t)strtol(entry->d_name, NULL, 10);
        if (pid <= 0 || pid == self_pid) {
            continue;
        }

        char state = get_proc_state(entry->d_name);
        if (state == 'Z') {
            continue;
        }

        if (match_process_name(entry->d_name, target_base)) {
            // printf(" %s found!!\r\n", entry->d_name);
            found = true;
            break;
        }

        // printf("readdir\r\n");
    }
    // printf("found = %d\r\n", found);
    closedir(dir);
    return found;
}
static void random_sleep_upto_5s(void)
{
    /* 生成 0 ~ 5000 毫秒之间的随机时长 */
    long total_ms = rand() % 5001L;

    struct timespec req = {
        .tv_sec = total_ms / 1000L,
        .tv_nsec = (total_ms % 1000L) * 1000000L
    };

    nanosleep(&req, NULL);
}
int ForkAndExec(char *exe_name, bool no_sleep) { 
    pid_t pid;
    char *argv[] = {exe_name, NULL};
    unsigned int seed = 0;
    
    if (IsProcessRunning(exe_name)) {
        return 0;
    }

    pid = fork();
    if(pid < 0){
        perror("fork");
        return pid;
    }
    else if(pid == 0) {
        if(!no_sleep){
            seed = (unsigned int)time(NULL) ^ (unsigned int)getpid() ^ (unsigned int)((uintptr_t)&seed);
            srand(seed);
            random_sleep_upto_5s();
        }
        execv(exe_name, argv);
        perror("execv");
        _exit(127);
    }

    return pid;
}