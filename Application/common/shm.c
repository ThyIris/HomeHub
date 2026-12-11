#include "shm.h"

void* Shm_Attach(const char *name, size_t length){
    int fd, ret;
    void *addr;
    bool is_created = false;

    fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0666);    // 如果是新创建的，初始大小为0，mmap会失败，所以需要在创建后使用ftruncate设置大小
    if(fd < 0){
        fd = shm_open(name, O_RDWR, 0666);
        if(fd < 0){
            printf("shm_open error\r\n");
            return NULL;
        }
    }
    else{
        is_created = true;
        ret = ftruncate(fd, length);
        if(ret < 0){
            perror("Shm ftruncate error");
            return NULL;
        }
    }

    addr = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if(addr == MAP_FAILED){
        printf("Shmmmap error\r\n");
        return NULL;
    }

    ret = close(fd);
    if(ret < 0)
        printf("Shm close error\r\n");

    if(!is_created && *((uint32_t *)addr) != HUB_MAGIC){
        printf("Shared memory magic mismatch\r\n");
        munmap(addr, length);
        return NULL;
    }
    else if(is_created){
        // 初始化
        memset(addr, 0, sizeof(SensorData_t));
        unsigned int temp = HUB_MAGIC;
        memcpy(&((SensorData_t *)addr)->magic, &temp, sizeof(((SensorData_t *)addr)->magic));

        /* ===================== 关键修复：共享内存锁的属性 =====================
         * 旧写法：pthread_mutex_init(&lock, NULL)
         *   第二个参数 NULL = PTHREAD_PROCESS_PRIVATE（进程内锁）。
         *   这把锁被 hubcore / sensord / GUI 三个独立进程共用，拿“进程内锁”
         *   做跨进程互斥属于未定义行为：平时靠原子 CAS 的快路径看着一切正常，
         *   但一旦真正发生竞争、需要进内核睡眠等待时，glibc 会走“私有 futex”，
         *   休眠者登记在各自进程的地址空间里，别的进程 unlock 时根本唤不醒它
         *   → 偶发、概率性地永久卡死在 pthread_mutex_lock（跑几十分钟“心跳停跳”
         *   就是它）。去掉所有锁自然绕开 futex，所以当时能稳定。
         *
         * 新写法：
         *   PTHREAD_PROCESS_SHARED —— 等待/唤醒走“这块共享内存本身”，
         *     跨进程有效，等待者能被别的进程的 unlock 正确唤醒。
         *   PTHREAD_MUTEX_ROBUST   —— 健壮锁：持锁进程若异常死亡，锁可被内核
         *     收回，下一个加锁者拿到 EOWNERDEAD（见 shm.h 的 Sensor_Lock），
         *     避免“一个人拿着锁挂了，所有人都永久阻塞”。
         *
         * 注意：pthread_* 系列函数返回 0 表示成功、正数表示错误码（不是 -1），
         *       所以判断一律用 != 0，不能用 < 0 或 !ret。
         * ==================================================================== */
        pthread_mutexattr_t attr;
        ret = pthread_mutexattr_init(&attr);
        if(ret != 0){
            printf("Failed to init mutex attr: %s\r\n", strerror(ret));
            return NULL;
        }

        ret = pthread_mutexattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
        if(ret != 0){
            printf("Failed to set mutex pshared: %s\r\n", strerror(ret));
            pthread_mutexattr_destroy(&attr);
            return NULL;
        }

        ret = pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST);
        if(ret != 0){
            /* 个别 libc 可能不支持 ROBUST；退化为“仅共享锁”也能解决本次死锁，
             * 只是失去“持锁者死亡后自动恢复”这层保险，故仅告警不中止。 */
            printf("Failed to set mutex robust: %s (continue as shared-only)\r\n", strerror(ret));
        }

        ret = pthread_mutex_init(&((SensorData_t *)addr)->lock, &attr);
        pthread_mutexattr_destroy(&attr);
        if(ret != 0){
            printf("Failed to initialize mutex: %s\r\n", strerror(ret));
            return NULL;
        }
    }
    
    return addr;
}

int Shm_Detach(void *addr, size_t length){
    return munmap(addr, length);
}
