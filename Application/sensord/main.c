#include "hub.h"
#include "iio_rw.h"
#include "shm.h"
#include "hub_log.h"
#include "jsonrpc.h"

int IIO_Get_Data_double(const char *device_name, const char *channel_name, double *data){
    int ret;
    int fd = IIO_OpenChannel(device_name, channel_name);
    if(fd < 0)
        return fd;
    ret = IIO_ReadChannel_double(fd, data);
    if(ret < 0)
        return ret;

    ret = close(fd);
    if(ret < 0)
        return ret;

    return 0;
}

int IIO_Get_Data_int(const char *device_name, const char *channel_name, int *data){
    int ret;
    int fd = IIO_OpenChannel(device_name, channel_name);
    if(fd < 0)
        return fd;
    ret = IIO_ReadChannel_int(fd, data);
    if(ret < 0)
        return ret;

    ret = close(fd);
    if(ret < 0)
        return ret;

    return 0;
}

static volatile sig_atomic_t g_quit;
static SensorData_t *sensor_data;
static int sensor_pipe_fd;
static sqlite3 *db = NULL;
static unsigned int sig_valid;
static bool sig_mq2_overrun = false, sig_first_blocked = false;
static int sig_blocked = 0;
static unsigned int sig_mq2_percent = 0;

static void QuitSignal_Handler(int sig){
    g_quit = 1;
}

static void Sigaction_Handler(int sig, siginfo_t *info, void *ctx){
    int ret;
    unsigned int valid = 0;
    int blocked = 0;
    unsigned int percent = 0;
    bool mq2_overrun = false, first_blocked = false;
    
    if(sig == BARRIER_DETECT_SIG){ // barrier detect
        ret = read(info->si_fd, &blocked, sizeof(blocked));
        if(ret >= 0){
            first_blocked = blocked ? true : false;
            valid |= BARRIER_DETECT_VALID_MASK | BLOCKED_FIRST_VALID_MASK;
            // printf("==============BARRIER_DETECT_SIG===================");
        }
    }
    else if(sig == MQ2_SIG){ // MQ2
        ret = read(info->si_fd, &percent, sizeof(percent));
        if(ret >= 0){
            valid |= MQ2_VALID_MASK | MQ2_OVERRUN_VALID_MASK;
            mq2_overrun = true;
        }
    }
    
    if(first_blocked){
        sig_first_blocked = first_blocked;
        sig_blocked = blocked;
    }
    if(mq2_overrun){
        sig_mq2_percent = percent;
        sig_mq2_overrun = mq2_overrun;
    }

    sig_valid = valid;

    // if(valid){
    //     ret = write(sensor_pipe_fd, "1", 1);
    //     if(ret < 0){
    //         HubLog(HUB_LOG_ERROR, "Failed to write to pipe", true, db);
    //     }
    //     valid = 0;
    // }
}

// void * Poll_Thread(void *arg){
//     int fd_icm20608;
//     // int iio_event_fd;  // 监视 IIO 事件
//     // struct iio_event_data iio_event;
//     int epoll_fd = epoll_create1(0);
//     struct epoll_event event;
//     struct epoll_event events[1];
//     int nfds;
//     char str[64];

//     struct {
//         int16_t raw_data[7];
//         int64_t timestamp   __attribute__((aligned(8)));
//     } icm20608_data = {0};
//     int ret = 0;
//     unsigned int valid = 0;

//     if (epoll_fd == -1) {
//         perror("epoll_create");
//         HubLog(HUB_LOG_ERROR, "Failed to create epoll", true, db);
//         ret = epoll_fd;
//         goto deinit;
//     }

//     sprintf(str, ICM20608_PATH_BASE "%d", IIO_GetIdByName(ICM20608_NAME));
//     fd_icm20608 = open(str, O_RDONLY);
//     if(fd_icm20608 < 0){
//         HubLog(HUB_LOG_ERROR, "Failed to open icm20608 sensor", true, db);
//         ret = fd_icm20608;
//         goto deinit;
//     }
//     else{
//         event.events = EPOLLIN;
//         event.data.fd = fd_icm20608;  // fd 是需要监视的文件描述符
//         ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd_icm20608, &event);
//         if(ret < 0){
//             perror("epoll_ctl");
//             HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
//             goto deinit;
//         }
//     } 

//     // ret = ioctl(fd_icm20608, IIO_GET_EVENT_FD_IOCTL, &iio_event_fd);
//     // if (ret == -1) {
//     //     perror("Failed to get event fd");
//     // }
//     // else {
//     //     event.events = EPOLLIN;
//     //     event.data.fd = iio_event_fd;  // fd 是需要监视的文件描述符
//     //     epoll_ctl(epoll_fd, EPOLL_CTL_ADD, iio_event_fd, &event);
//     // }

//     ret = ICM20608_TriggerEnable(ICM20608_NAME);
//     if(ret < 0){
//         HubLog(HUB_LOG_ERROR, "Failed to enable trigger", true, db);
//         goto deinit;
//     }

//     while(!g_quit){
//         // static int write_count = 0;
//         // if(++write_count % 100 == 0)
//         //     printf("Poll_Thread before epoll running\n", ret);

//         nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 500);
//         if(nfds <= 0)
//             continue;

//         // if(write_count % 100 == 0)
//         //     printf("Poll_Thread epoll running\n", ret);

//         for (int i = 0; i < nfds; i++) {
//             if (events[i].events & EPOLLIN) {
//                 if (fd_icm20608 == events[i].data.fd) {
//                     ret = read(fd_icm20608, &icm20608_data, sizeof(icm20608_data));
//                     if(ret < 0)
//                         HubLog(HUB_LOG_ERROR, "icm20608 read error", true, db);
//                     else
//                         valid |= ICM20608_ALL_VALID_MASK;
//                 }
//                 // else if(iio_event_fd == events[i].data.fd){
//                 //     ret = read(iio_event_fd, &iio_event, sizeof(iio_event));
//                 //     if (ret < 0)
//                 //         printf("iio_event read error\r\n");
//                 //     else
//                 //         valid |= ICM20608_EVENT_VALID_MASK;
//                 // }
//             }
//         }

//         // if(write_count % 100 == 0)
//         //     printf("Poll_Thread running\n", ret);

//         Sensor_Lock(sensor_data);

//         // if(write_count % 100 == 0)
//         //     printf("lock\n", ret);

//         sensor_data->valid |= valid;
//         sensor_data->accel_x_raw = icm20608_data.raw_data[0];
//         sensor_data->accel_y_raw = icm20608_data.raw_data[1];
//         sensor_data->accel_z_raw = icm20608_data.raw_data[2];
//         sensor_data->gyro_x_raw = icm20608_data.raw_data[3];
//         sensor_data->gyro_y_raw = icm20608_data.raw_data[4];
//         sensor_data->gyro_z_raw = icm20608_data.raw_data[5];
//         sensor_data->temp_raw = icm20608_data.raw_data[6];
//         sensor_data->icm_raw_timestamp = icm20608_data.timestamp;
//         valid = sensor_data->valid;

//         Sensor_UnLock(sensor_data);

//         // if(write_count % 100 == 0)
//         //     printf("unlock\n", ret);

//         if(valid){
//             ret = write(sensor_pipe_fd, "1", 1);
//             if(ret < 0){
//                 HubLog(HUB_LOG_ERROR, "Failed to write to pipe", true, db);
//                 continue;
//             }
//             valid = 0;
//         }
//     }
// deinit:
//     g_quit = 1;
//     ret = ICM20608_TriggerDisable(ICM20608_NAME);
//     if(ret < 0){
//         HubLog(HUB_LOG_ERROR, "Failed to disable trigger", true, db);
//     }
//     // close(iio_event_fd);
//     close(fd_icm20608);
    
//     HubLog(HUB_LOG_WARN, "sensord poll thread exit", false, NULL);
//     HubLog(HUB_LOG_WARN, "sensord poll thread exit", true, db);

//     return((void *)ret);
// }

int main(void){
    int fd_mq2, fd_barrierdetect;
    unsigned int status = 0, valid = 0;
    int ret, k = 0;
    double humidity=0, temperature=0;
    double intensity_clear=0;
    int intensity_ir=0, proximity=0;
    double accel_x=0, accel_y=0, accel_z=0, gyro_x=0, gyro_y=0, gyro_z=0;
    double icm_temp=0;
    int blocked = 0;
    unsigned int percent = 0;
    pthread_t pthread;
    int fd;
    int flag;
    struct sigaction sa = {0};
    sigset_t sigset;
    struct timespec time_now, time_pre;
    unsigned int heartbeats;
    char str[128];
    int sensord_socket_fd;

    sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出

    HubLog_Init(SENSORD_APPNAME);
    
    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
        goto deinit;
    }

    ret = sigemptyset(&sigset);
    if(ret < 0){
        perror("Failed to empty sigset\r\n");
        HubLog(HUB_LOG_ERROR, "Failed to empty sigset", true, db);
        goto deinit;
    }

    ret = sigaddset(&sigset, BARRIER_DETECT_SIG);
    if(ret < 0){
        perror("Failed to add sigset");
        HubLog(HUB_LOG_ERROR, "Failed to add sigset", true, db);
        goto deinit;
    }
    ret = sigaddset(&sigset, MQ2_SIG);
    if(ret < 0){
        perror("Failed to add sigset");
        HubLog(HUB_LOG_ERROR, "Failed to add sigset", true, db);
        goto deinit;
    }

    ret = sigprocmask(SIG_BLOCK, &sigset, NULL);
    if(ret < 0){
        perror("Failed to block signal");
        HubLog(HUB_LOG_ERROR, "Failed to block signal", true, db);
        goto deinit;
    }

    sa.sa_handler = QuitSignal_Handler;
    sa.sa_flags = 0;
    ret = sigaction(SIGINT, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }
    ret = sigaction(SIGTERM, &sa, NULL);
    if(ret < 0){
        perror("Failed to set signal handler");
        HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        goto deinit;
    }
    signal(SIGPIPE, SIG_IGN);
     
    // 此进程只发送，不接收 watchdogd 回应
    sensord_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (sensord_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "Failed to create socket", true, db);
        ret = sensord_socket_fd;
        goto deinit;
    }

    // 打开传感器共享内存
    sensor_data = (SensorData_t *)Shm_Attach(SENSOR_DATA_SHM_NAME, sizeof(SensorData_t));
    if(!sensor_data){
        HubLog(HUB_LOG_ERROR, "Failed to attach shared memory", true, db);
        ret = -1;
        goto deinit;
    }

    sensor_pipe_fd = open(SENSORD_PIPE_PATHNAME, O_WRONLY);
    if(sensor_pipe_fd < 0){
        HubLog(HUB_LOG_ERROR, "Failed to open pipe", true, db);
        ret = sensor_pipe_fd;
        goto deinit;
    }

    flag = fcntl(sensor_pipe_fd, F_GETFL);
    ret = fcntl(sensor_pipe_fd, F_SETFL, flag | O_NONBLOCK);
    if(ret < 0){
        HubLog(HUB_LOG_WARN, "Failed to set pipe non-blocking", true, db);
    }

    // 扫描各个传感器文件
    IIO_ScanDevices(&status);

    snprintf(str, sizeof(str), ICM20608_PATH_BASE "%d", IIO_GetIdByName(ICM20608_NAME));
    fd = open(str, O_RDONLY);
    if(fd < 0){
        HubLog(HUB_LOG_ERROR, "Failed to open ICM20608 sensor", true, db);
    }
    else {
        status |= ICM20608_DEV_MASK;
        close(fd);
    }

    fd_barrierdetect = open(BARRIER_DETECT_PATH, O_RDONLY);
    if(fd_barrierdetect < 0){
        HubLog(HUB_LOG_ERROR, "Failed to open BarrierDetect sensor", true, db);
    }
    else {
        status |= BARRIER_DETECT_MASK;
        
        sa.sa_sigaction = &Sigaction_Handler;
        sa.sa_flags = SA_SIGINFO | SA_RESTART;
        ret = sigaction(BARRIER_DETECT_SIG, &sa, NULL);
        if(ret < 0){
            perror("Failed to set signal handler");
            HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        }
        else{
            fcntl(fd_barrierdetect, F_SETOWN, getpid());
            fcntl(fd_barrierdetect, F_SETSIG, BARRIER_DETECT_SIG);
            flag = fcntl(fd_barrierdetect, F_GETFL); //先获取原来的 flag
            fcntl(fd_barrierdetect, F_SETFL, flag | O_ASYNC); //重新设置 flag
        }
    }

    fd_mq2 = open(MQ2_PATH, O_RDONLY);
    if(fd_mq2 < 0){
        HubLog(HUB_LOG_ERROR, "Failed to open MQ2 sensor", true, db);
    }
    else {
        status |= MQ2_MASK;

        sa.sa_sigaction = &Sigaction_Handler;
        sa.sa_flags = SA_SIGINFO | SA_RESTART;
        ret = sigaction(MQ2_SIG, &sa, NULL);
        if(ret < 0){
            perror("Failed to set signal handler");
            HubLog(HUB_LOG_ERROR, "Failed to set signal handler", true, db);
        }
        else{
            fcntl(fd_mq2, F_SETOWN, getpid());
            fcntl(fd_mq2, F_SETSIG, MQ2_SIG);
            flag = fcntl(fd_mq2, F_GETFL); //先获取原来的 flag
            fcntl(fd_mq2, F_SETFL, flag | O_ASYNC); //重新设置 flag
        }
    }

    // 创建线程专门 poll 轮询
    // ret = pthread_create(&pthread, NULL, Poll_Thread, NULL);
    // if(ret < 0){
    //     HubLog(HUB_LOG_ERROR, "Failed to create thread", true, db);
    //     goto deinit;
    // }

    // 已经是多线程时需要使用 pthread_sigmask
    ret = pthread_sigmask(SIG_UNBLOCK, &sigset, NULL);
    if(ret < 0){
        perror("Failed to unblock signal");
        HubLog(HUB_LOG_ERROR, "Failed to unblock signal", true, db);
        goto deinit;
    }

    // 加锁，将传感器状态写入共享内存
    Sensor_Lock(sensor_data);

    sensor_data->status = status;

    Sensor_UnLock(sensor_data);

    clock_gettime(CLOCK_MONOTONIC, &time_pre);

    // 循环读取传感器数据
    while(!g_quit){
        // printf("sensord running\r\n");
        // if(k >= 10){
        static int k = 0;
        if(k % 10 == 0){
            ret = IIO_Get_Data_double(DHT11_NAME, HUMIDITY_INPUT_NAME, &humidity);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read humidity", false, NULL);
            else
                valid |= DHT11_HUMIDITY_VALID_MASK;

            ret = IIO_Get_Data_double(DHT11_NAME, TEMP_INPUT_NAME, &temperature);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read temperature", false, NULL);
            else
                valid |= DHT11_TEMP_VALID_MASK;

            ret = IIO_Get_Data_double(ICM20608_NAME, TEMP_INPUT_NAME, &icm_temp);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read icm_temp", true, db);
            else
                valid |= ICM20608_TEMP_VALID_MASK;
        }
        if(k % 3 == 0){
            ret = IIO_Get_Data_double(AP3216C_NAME, INTENSITY_CLEAR_INPUT_NAME, &intensity_clear);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read intensity_clear", true, db);
            else
                valid |= AP3216C_CLEAR_VALID_MASK;

            ret = IIO_Get_Data_int(AP3216C_NAME, INTENSITY_IR_INPUT_NAME, &intensity_ir);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read intensity_ir", true, db);
            else
                valid |= AP3216C_IR_VALID_MASK;
            
            ret = IIO_Get_Data_int(AP3216C_NAME, PROXIMITY_INPUT_NAME, &proximity);
            if(ret < 0)
                HubLog(HUB_LOG_WARN, "Failed to read proximity", true, db);
            else
                valid |= AP3216C_PROX_VALID_MASK;
        }

        if(k >= 30)
            k = 0;
        else
            k++;

        ret = IIO_Get_Data_double(ICM20608_NAME, ACCEL_X_INPUT_NAME, &accel_x);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read accel_x", true, db);
        else
            valid |= ICM20608_ACCEL_X_VALID_MASK;
        
        ret = IIO_Get_Data_double(ICM20608_NAME, ACCEL_Y_INPUT_NAME, &accel_y);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read accel_y", true, db);
        else
            valid |= ICM20608_ACCEL_Y_VALID_MASK;
        
        ret = IIO_Get_Data_double(ICM20608_NAME, ACCEL_Z_INPUT_NAME, &accel_z);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read accel_z", true, db);
        else
            valid |= ICM20608_ACCEL_Z_VALID_MASK;
        

        ret = IIO_Get_Data_double(ICM20608_NAME, ANGLVEL_X_INPUT_NAME, &gyro_x);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read gyro_x", true, db);
        else
            valid |= ICM20608_ANGLVEL_X_VALID_MASK;
        
        ret = IIO_Get_Data_double(ICM20608_NAME, ANGLVEL_Y_INPUT_NAME, &gyro_y);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read gyro_y", true, db);
        else
            valid |= ICM20608_ANGLVEL_Y_VALID_MASK;
        
        ret = IIO_Get_Data_double(ICM20608_NAME, ANGLVEL_Z_INPUT_NAME, &gyro_z);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read gyro_z", true, db);
        else
            valid |= ICM20608_ANGLVEL_Z_VALID_MASK;
        

        ret = read(fd_barrierdetect, &blocked, sizeof(blocked));
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read barrier detect", true, db);
        else
            valid |= BARRIER_DETECT_VALID_MASK;
        
        ret = read(fd_mq2, &percent, sizeof(percent));
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "Failed to read MQ2", true, db);
        else
            valid |= MQ2_VALID_MASK;

        // static int write_count = 0;
        // if(++write_count % 100 == 0)
        //     printf("Main_Thread running\n", ret);
        // 加锁，将传感器数据写入共享内存
        Sensor_Lock(sensor_data);

        // if(write_count % 100 == 0)
        //     printf("Main_Thread lock\n", ret);

        if(sig_valid & BLOCKED_FIRST_VALID_MASK){
            sensor_data->first_blocked = sig_first_blocked;
            sensor_data->blocked = sig_blocked;
        }
        if(sig_valid & MQ2_OVERRUN_VALID_MASK){
            sensor_data->mq2_percent = sig_mq2_percent;
            sensor_data->mq2_overrun = sig_mq2_overrun;
        }
        valid |= sig_valid;

        sensor_data->humidity = humidity;
        sensor_data->temperature = temperature;
        sensor_data->intensity_clear = intensity_clear;
        sensor_data->intensity_ir = intensity_ir;
        sensor_data->proximity = proximity;
        sensor_data->accel_x = accel_x;
        sensor_data->accel_y = accel_y;
        sensor_data->accel_z = accel_z;
        sensor_data->gyro_x = gyro_x;
        sensor_data->gyro_y = gyro_y;
        sensor_data->gyro_z = gyro_z;
        sensor_data->icm_temp = icm_temp;
        sensor_data->valid |= valid;
        sensor_data->blocked = blocked;
        sensor_data->mq2_percent = percent;
        valid = sensor_data->valid;

        Sensor_UnLock(sensor_data);

        // if(write_count % 100 == 0)
        //     printf("Main_Thread unlock\n", ret);

        // static int write_count = 0;
        // if(++write_count % 100 == 0)
        //     printf("Sensord_Thread running\n", ret);

        if(valid){
            ret = write(sensor_pipe_fd, "1", 1);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "Failed to write to pipe", true, db);
            }
            valid = 0;
            sig_valid = 0;
        }

        clock_gettime(CLOCK_MONOTONIC, &time_now);
        if(time_now.tv_sec - time_pre.tv_sec > 0){
            ret = CJson_SocketSend(WATCHDOGD_OBJECT_SENSORD_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, sensord_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
            if(ret < 0){
                HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);
            }

            clock_gettime(CLOCK_MONOTONIC, &time_pre);
        }
        
        usleep(200000);
    }

    if(status & BARRIER_DETECT_MASK){
        close(fd_barrierdetect);
    }
    if(status & MQ2_MASK){
        close(fd_mq2);
    }

deinit:
    g_quit = 1;
    int ret_pthread;
    // ret_pthread = pthread_join(pthread, NULL);
    // if(ret_pthread < 0){
    //     HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
    //     ret = ret_pthread;
    // }

    close(sensor_pipe_fd);
    Shm_Detach(sensor_data, sizeof(SensorData_t));

    HubLog(HUB_LOG_WARN, "sensord exit", false, NULL);
    HubLog(HUB_LOG_WARN, "sensord exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();

    return ret;
}