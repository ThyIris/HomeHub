#ifndef __SHM_H
#define __SHM_H

#include "hub.h"

#ifdef __cplusplus
extern "C" {
#endif

void* Shm_Attach(const char *name, size_t length);
int Shm_Detach(void *addr, size_t length);

#ifdef __cplusplus
}
#endif

/*
 * Sensor_Lock —— 共享内存传感器锁的统一加锁入口。
 *
 * 为什么不再直接调用 pthread_mutex_lock：
 *   这把锁是跨进程（hubcore / sensord / GUI）共用的，创建时已设为
 *   PTHREAD_PROCESS_SHARED + PTHREAD_MUTEX_ROBUST（见 shm.c）。
 *   健壮锁(ROBUST)带来一个新的返回情况：若上一个持锁进程在持锁期间
 *   异常退出（崩溃/被杀），下一个来 lock 的进程会被内核立刻授予锁，
 *   但返回 EOWNERDEAD，表示“受保护的数据可能只改了一半、状态不明”。
 *   此时必须调用 pthread_mutex_consistent() 明确表示“我接手这份数据，
 *   可以继续当正常锁用”；否则一旦直接 unlock，内核会把该锁判为
 *   ENOTRECOVERABLE（永久报废），之后所有进程都再也拿不到这把锁。
 *
 * 对本项目而言：传感器数据每轮都会全量覆盖，个别字段脏一次无伤大雅，
 * 因此选择“接手继续用”，而不是让锁报废。
 *
 * 返回：0 表示加锁成功；其它值为错误码。
 * 用法：把原先的 pthread_mutex_lock(&xxx->lock) 换成 Sensor_Lock(xxx)，
 *       unlock 依旧是 pthread_mutex_unlock(&xxx->lock)。
 */
static inline int Sensor_Lock(SensorData_t *d)
{
    int r = pthread_mutex_lock(&d->lock);
    if (r == EOWNERDEAD) {
        /* 上一个持锁进程已死，数据可能不一致；认了并修复锁状态 */
        r = pthread_mutex_consistent(&d->lock);
    }
    return r;
}

static inline int Sensor_UnLock(SensorData_t *d) {
    return pthread_mutex_unlock(&d->lock);
}

#endif