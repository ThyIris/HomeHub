#include "hub.h"
#include "iio_rw.h"
#include "jsonrpc.h"
#include "hub_log.h"

#define EPOLL_NUM               1

CtrldActionIoctl_t beep_action_ioctl[] = {
    [0] = {
        .action_name = CTRLD_ACTION_RING,
        .ioctl_cmd = CMD_BEEP_RING,
    },
    [1] = {
        .action_name = CTRLD_ACTION_SET_INTERVAL_MS,
        .ioctl_cmd = CMD_BEEP_SET_INTERVAL_MS,
    },
    [2] = {
        .action_name = CTRLD_ACTION_SET_TIMES,
        .ioctl_cmd = CMD_BEEP_SET_TIMES,
    },
};

CtrldActionIoctl_t asppro_action_ioctl[] = {
    [0] = {
        .action_name = CTRLD_ACTION_SEND_COMMAND,
        .ioctl_cmd = CMD_ASPPRO_SEND_COMMAND,
    },
};

#define PATH_BUF_LEN              128

static char Intensity_Scale_Path[PATH_BUF_LEN];
static char Proximity_Scale_Path[PATH_BUF_LEN];
static char Accel_Scale_Path[PATH_BUF_LEN];
static char Anglvel_Scale_Path[PATH_BUF_LEN];

static CtrldInfo_t ctrld_info[] = {
    [0] = {
        .object_name = CTRLD_INTENSITY_SCALE_OBJECT_NAME,
        .dev_node_name = AP3216C_NAME,
        .is_iio_device = true,
        .channel_name = INTENSITY_CLEAR_SCALE_NAME,
        .action_wr_name = CTRLD_ACTION_SET_SCALE,
    },
    [1] = {
        .object_name = CTRLD_PROXIMITY_SCALE_OBJECT_NAME,
        .dev_node_name = AP3216C_NAME,
        .is_iio_device = true,
        .channel_name = PROXIMITY_SCALE_NAME,
        .action_wr_name = CTRLD_ACTION_SET_SCALE,
    },
    [2] = {
        .object_name = CTRLD_ACCEL_SCALE_OBJECT_NAME,
        .dev_node_name = ICM20608_NAME,
        .is_iio_device = true,
        .channel_name = ACCEL_SCALE_NAME,
        .action_wr_name = CTRLD_ACTION_SET_SCALE,
    },
    [3] = {
        .object_name = CTRLD_ANGLVEL_SCALE_OBJECT_NAME,
        .dev_node_name = ICM20608_NAME,
        .is_iio_device = true,
        .channel_name = ANGLVEL_SCALE_NAME,
        .action_wr_name = CTRLD_ACTION_SET_SCALE,
    },
    [4] = {
        .object_name = CTRLD_ICM20608_FREQ_OBJECT_NAME,
        .dev_node_name = ICM20608_NAME,
        .is_iio_device = true,
        .channel_name = SAMPLING_FREQUENCY_NAME,
        .action_wr_name = CTRLD_ACTION_SET_FREQUENCY,
    },
    [5] = {
        .object_name = CTRLD_BACKLIGHT_OBJECT_NAME,
        .dev_node_name = BACKLIGHT_PATH,
        .action_wr_name = CTRLD_ACTION_SET_VALUE,
    },
    [6] = {
        .object_name = CTRLD_LIGHTSTRIP_OBJECT_NAME,
        .dev_node_name = LIGHTSTRIP_PATH,
        .action_wr_name = CTRLD_ACTION_SET_VALUE,
    },
    [7] = {
        .object_name = CTRLD_MQ2_OBJECT_NAME,
        .dev_node_name = MQ2_PATH,
        .action_wr_name = CTRLD_ACTION_SET_THRESHOLD,
    },
    [8] = {
        .object_name = CTRLD_BEEP_OBJECT_NAME,
        .dev_node_name = BEEP_PATH,
        .action_ioctl = beep_action_ioctl,
        .action_ioctl_num = ARRAYSIZE(beep_action_ioctl),
    },
    [9] = {
        .object_name = CTRLD_ASPPRO_OBJECT_NAME,
        .dev_node_name = ASPPRO_PATH,
        .action_ioctl = asppro_action_ioctl,
        .action_ioctl_num = ARRAYSIZE(asppro_action_ioctl),
    },
};

int Ctrld_DistributeAction(char *object_name, char *action_name, int param){ 
    int fd, ret;
    IIO_Channel_t *channel;
    IIO_Control_Channel_t * control_channel;

    for(int i = 0; i < ARRAYSIZE(ctrld_info); i++){
        if(strcmp(object_name, ctrld_info[i].object_name) != 0){
            if(i >= ARRAYSIZE(ctrld_info) - 1)
                return -3;
            continue;
        }
        
        if(ctrld_info[i].is_iio_device){
            channel = IIO_GetCommonChannel_ByName(ctrld_info[i].dev_node_name, ctrld_info[i].channel_name);
            if(channel){
                if(param < 0 || param >= channel->avail_scale_num)
                    return -2;

                fd = IIO_OpenChannel(ctrld_info[i].dev_node_name, ctrld_info[i].channel_name);
                if(fd < 0)
                    return fd;

                ret = IIO_WriteChannel(fd, channel->avail_scales[param]);
                if(ret < 0){
                    close(fd);
                    return ret;
                }
            }
            else {
                fd = IIO_OpenChannel(ctrld_info[i].dev_node_name, ctrld_info[i].channel_name);
                if(fd < 0)
                    return fd;

                ret = IIO_WriteChannel(fd, param);
                if(ret < 0){
                    close(fd);
                    return ret;
                }
            }
        }
        else{
            fd = open(ctrld_info[i].dev_node_name, O_WRONLY);
            if(fd < 0)
                return fd;
            if(ctrld_info[i].action_wr_name && strcmp(ctrld_info[i].action_wr_name, action_name) == 0){
                ret = write(fd, &param, sizeof(param));
                if(ret < 0){
                    close(fd);
                    return ret;
                }
            }
            else if(ctrld_info[i].action_ioctl) {
                for(int j = 0; j < ctrld_info[i].action_ioctl_num; j++){
                    if(strcmp(ctrld_info[i].action_ioctl[j].action_name, action_name) == 0){
                        ret = ioctl(fd, ctrld_info[i].action_ioctl[j].ioctl_cmd, param);
                        if(ret < 0){
                            close(fd);
                            return ret;
                        }
                        break;
                    }
                }
            }
        }

        break;
    }

    ret = close(fd);
    if(ret < 0)
        return ret;
    
    return 0;
}

int Ctrld_StatusRecover(sqlite3 *db){ 
    int param;
    int ret;
    bool valid;

    for(int i = 0; i < ARRAYSIZE(ctrld_info); i++){
        if(ctrld_info[i].action_wr_name){
            ret = DB_GetSensorStatus(db, ctrld_info[i].object_name, ctrld_info[i].action_wr_name, &param, &valid);
            if(ret < 0){
                printf("DB_GetSensorStatus ctrld_info[%d].action_wr_name failed: %s, %s: %d\r\n", i, ctrld_info[i].object_name, ctrld_info[i].action_wr_name, param);
                return ret;
            }
            if(!valid)
                continue;

            ret = Ctrld_DistributeAction(ctrld_info[i].object_name, ctrld_info[i].action_wr_name, param);
            if(ret < 0){
                printf("Ctrld_DistributeAction ctrld_info[%d].action_wr_name failed: %s, %s: %d\r\n", i, ctrld_info[i].object_name, ctrld_info[i].action_wr_name, param);
                return ret;
            }
        }
        else if(ctrld_info[i].action_ioctl){
            for(int j = 0; j < ctrld_info[i].action_ioctl_num; j++){
                ret = DB_GetSensorStatus(db, ctrld_info[i].object_name, ctrld_info[i].action_ioctl[j].action_name, &param, &valid);
                if(ret < 0){
                    printf("DB_GetSensorStatus ctrld_info[%d].action_ioctl[%d] failed: %s, %s: %d\r\n", i, j, ctrld_info[i].object_name, ctrld_info[i].action_ioctl[j].action_name, param);
                    return ret;
                }
                if(!valid)
                    continue;

                ret = Ctrld_DistributeAction(ctrld_info[i].object_name, ctrld_info[i].action_ioctl[j].action_name, param);
                if(ret < 0){
                    printf("Ctrld_DistributeAction ctrld_info[%d].action_ioctl[%d] failed: %s, %s: %d\r\n", i, j, ctrld_info[i].object_name, ctrld_info[i].action_ioctl[j].action_name, param);
                    return ret;
                }
            }
        }
    }
}

static volatile sig_atomic_t g_quit;
static void QuitSignal_Handler(int sig){
    g_quit = 1;
}

int main(void){
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[EPOLL_NUM];
    int nfds;
    int ret=0;
    struct sigaction sa = {0};
    char cjson_str[CJSON_BUF_LEN], object_name[CJSON_MEMBER_BUF_LEN], action_name[CJSON_MEMBER_BUF_LEN];
    bool cjson_is_ret;
    int cjson_param;
    int ctrl_socket_fd;
    struct sockaddr_un socket_addr;
    int socket_addr_len;
    int get_data_flag = 0;
    unsigned int status;
    struct timespec time_now, time_pre;
    unsigned int heartbeats;
    char str[128];
    sqlite3 *db = NULL;

    sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出
    
    HubLog_Init(CTRLD_APPNAME);

    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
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

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll_fd", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    //创建socket
    unlink(CTRLD_SOCKET_PATHNAME);
    ctrl_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (ctrl_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "Failed to create socket", true, db);
        ret = ctrl_socket_fd;
        goto deinit;
    }

    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, CTRLD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);
    //绑定
    ret = bind(ctrl_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，socket文件就会被创建
    if (ret < 0) {
        perror("bind error");
        HubLog(HUB_LOG_ERROR, "Failed to bind socket", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = ctrl_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, ctrl_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    // 扫描各个 IIO 传感器文件
    IIO_ScanDevices(&status);

    ret = Ctrld_StatusRecover(db);
    if(ret < 0)
        HubLog(HUB_LOG_WARN, "Failed to recover all status", true, db);
    else
        HubLog(HUB_LOG_INFO, "Recover status successfully", true, db);

    clock_gettime(CLOCK_MONOTONIC, &time_pre);

    while(!g_quit){
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 500);
        if(nfds < 0)
            continue;
        
        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLIN) {
                if (ctrl_socket_fd == events[i].data.fd) {
                    ret = recvfrom(ctrl_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
                    if(ret <= 0){
                        perror("recvfrom error");
                        HubLog(HUB_LOG_ERROR, "recvfrom error", true, db);
                    } 
                    else {
                        cjson_str[ret] = '\0';
                        get_data_flag = 1;
                    }
                }
            }
        }

        if(get_data_flag) {
            get_data_flag = 0;

            ret = CJson_Parse_Socket(object_name, action_name, &cjson_param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
            }
            else if(!cjson_is_ret){  // 控制报文
                // HubLog(HUB_LOG_DEBUG, "Ctrld_DistributeAction", true, db);
                ret = Ctrld_DistributeAction(object_name, action_name, cjson_param);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "Ctrld_DistributeAction error", true, db);
                    ret = CJson_SocketSend(object_name, action_name, -1, true, ctrl_socket_fd, HUBCORE_SOCKET_PATHNAME);
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "CJson_SocketSend error", true, db);
                }
                else{
                    ret = CJson_SocketSend(object_name, action_name, 0, true, ctrl_socket_fd, HUBCORE_SOCKET_PATHNAME);
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "CJson_SocketSend error", true, db);
                }
            }
            else {  // 回应报文
                if(cjson_param == 0){
                    // if(strcmp(WATCHDOGD_OBJECT_CTRLD_NAME, object_name) == 0 && strcmp(WATCHDOGD_ACTION_HEARTBEAT, action_name) == 0)
                        
                    // snprintf(str, sizeof(str), "object: %s, action: %s ok", object_name, action_name);
                    // HubLog(HUB_LOG_INFO, str, false, NULL);
                }
                else {
                    snprintf(str, sizeof(str), "object: %s, action: %s failed", object_name, action_name);
                    HubLog(HUB_LOG_WARN, str, false, NULL);
                }
            }
        }

        clock_gettime(CLOCK_MONOTONIC, &time_now);
        if(time_now.tv_sec - time_pre.tv_sec > 0){
            ret = CJson_SocketSend(WATCHDOGD_OBJECT_CTRLD_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, ctrl_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
            if(ret < 0)
                HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);
            
            clock_gettime(CLOCK_MONOTONIC, &time_pre);
        }
    }

deinit:
    g_quit = 1;

    HubLog(HUB_LOG_WARN, "ctrld exit", false, NULL);
    HubLog(HUB_LOG_WARN, "ctrld exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    return ret;
}
