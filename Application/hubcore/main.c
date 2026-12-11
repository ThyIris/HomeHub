#include "hub.h"
#include "shm.h"
#include "jsonrpc.h"
#include "fork_exec.h"
#include "hub_log.h"
#include "iio_rw.h"
#include "mqtt.h"
#include "asoundlib.h"

#define EPOLL_NUM       3

static unsigned int sensor_status;
static unsigned int sensor_valid;

static SensorDataLocal_t sensor_data;

static SensorData_t *sensor_data_shared;

static volatile sig_atomic_t g_quit;
static sqlite3 *db = NULL;
static int hubcore_socket_fd = -1;
static int fd_icm20608 = -1, iio_event_fd = -1;

static _Atomic bool g_backlight_on = true;
static _Atomic bool g_mqtt_online = false;
static _Atomic bool g_mqtt_send_pic = false;

int Sensor_UpdateData(void){
    Sensor_Lock(sensor_data_shared);

    if(sensor_data_shared->valid & DHT11_HUMIDITY_VALID_MASK)
        sensor_data.humidity = sensor_data_shared->humidity;
    if(sensor_data_shared->valid & DHT11_TEMP_VALID_MASK)
        sensor_data.temperature = sensor_data_shared->temperature;
    if(sensor_data_shared->valid & AP3216C_CLEAR_VALID_MASK)
        sensor_data.intensity_clear = sensor_data_shared->intensity_clear;
    if(sensor_data_shared->valid & AP3216C_IR_VALID_MASK)
        sensor_data.intensity_ir = sensor_data_shared->intensity_ir;
    if(sensor_data_shared->valid & AP3216C_PROX_VALID_MASK)
        sensor_data.proximity = sensor_data_shared->proximity;
    if(sensor_data_shared->valid & ICM20608_ACCEL_X_VALID_MASK)
        sensor_data.accel_x = sensor_data_shared->accel_x;
    if(sensor_data_shared->valid & ICM20608_ACCEL_Y_VALID_MASK)
        sensor_data.accel_y = sensor_data_shared->accel_y;
    if(sensor_data_shared->valid & ICM20608_ACCEL_Z_VALID_MASK)
        sensor_data.accel_z = sensor_data_shared->accel_z;
    if(sensor_data_shared->valid & ICM20608_ANGLVEL_X_VALID_MASK)
        sensor_data.gyro_x = sensor_data_shared->gyro_x;
    if(sensor_data_shared->valid & ICM20608_ANGLVEL_Y_VALID_MASK)
        sensor_data.gyro_y = sensor_data_shared->gyro_y;
    if(sensor_data_shared->valid & ICM20608_ANGLVEL_Z_VALID_MASK)
        sensor_data.gyro_z = sensor_data_shared->gyro_z;
    if(sensor_data_shared->valid & ICM20608_TEMP_VALID_MASK)
        sensor_data.icm_temp = sensor_data_shared->icm_temp;
    if(sensor_data_shared->valid & BARRIER_DETECT_VALID_MASK)
        sensor_data.blocked = sensor_data_shared->blocked;
    if(sensor_data_shared->valid & MQ2_VALID_MASK){
        sensor_data.mq2_percent = sensor_data_shared->mq2_percent;
    }
    if(sensor_data_shared->valid & ICM20608_ALL_VALID_MASK){
        sensor_data.accel_x_raw = sensor_data_shared->accel_x_raw;
        sensor_data.accel_y_raw = sensor_data_shared->accel_y_raw;
        sensor_data.accel_z_raw = sensor_data_shared->accel_z_raw;
        sensor_data.gyro_x_raw = sensor_data_shared->gyro_x_raw;
        sensor_data.gyro_y_raw = sensor_data_shared->gyro_y_raw;
        sensor_data.gyro_z_raw = sensor_data_shared->gyro_z_raw;
        sensor_data.temp_raw = sensor_data_shared->temp_raw;
        sensor_data.icm_raw_timestamp = sensor_data_shared->icm_raw_timestamp;
    }
    if(sensor_data_shared->valid & MQ2_OVERRUN_VALID_MASK)
        sensor_data.mq2_overrun = sensor_data_shared->mq2_overrun;
    if(sensor_data_shared->valid & BLOCKED_FIRST_VALID_MASK)
        sensor_data.first_blocked = sensor_data_shared->first_blocked;

    sensor_valid = sensor_data_shared->valid;
    sensor_data_shared->valid = 0;

    Sensor_UnLock(sensor_data_shared);

    return 0;
}

// void *Print_Thread(void *arg){

//     while(!g_quit){
//         printf("Valid: 0x%X\r\n", sensor_valid);
//         printf("Humidity: %.2f%%, Temperature: %.2fC\r\n", sensor_data.humidity, sensor_data.temperature);
//         printf("Clear: %.2f lux, IR: %d, Proximity: %d\r\n", sensor_data.intensity_clear, sensor_data.intensity_ir, sensor_data.proximity);
//         printf("Accel: %.2f, %.2f, %.2f\r\n", sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z);
//         printf("Gyro: %.2f, %.2f, %.2f\r\n", sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z);
//         printf("MQ2: %d%%, blocked: %d\r\n", sensor_data.mq2_percent, sensor_data.blocked);
//         printf("Accel_x_raw: %d, Accel_y_raw: %d, Accel_z_raw: %d\r\n", sensor_data.accel_x_raw, sensor_data.accel_y_raw, sensor_data.accel_z_raw);
//         printf("Gyro_x_raw: %d, Gyro_y_raw: %d, Gyro_z_raw: %d\r\n", sensor_data.gyro_x_raw, sensor_data.gyro_y_raw, sensor_data.gyro_z_raw);
//         printf("temp_raw: %d, timestamp: %lld\r\n", sensor_data.temp_raw, sensor_data.icm_raw_timestamp);
//         printf("MQ2 overrun: %d, first blocked: %d\r\n", sensor_data.mq2_overrun, sensor_data.first_blocked);

//         sleep(1);
//     }

//     return (void *)0;
// }

static void QuitSignal_Handler(int sig){
    g_quit = 1;
}

/**
 * 根据输入设备名称查找对应的 /dev/input/eventX 路径
 * @param target_name 目标设备名称（例如 "gpio-keys"、"Goodix Capacitive TouchScreen"）
 * @param out_path    输出缓冲区，用于接收完整路径
 * @param out_size    缓冲区大小
 * @return 0 成功找到；-1 未找到或出错
 */
int InputDev_FindByName(const char *target_name, char *out_path, size_t out_size)
{
    if (!target_name || !out_path || out_size == 0) {
        return -1;
    }

    for (int i = 0; i < MAX_DEVICES; i++) {
        char path[64];
        char name[64] = {0};
        int fd;

        snprintf(path, sizeof(path), INPUT_EVENT_PATH, i);

        fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
            continue;          // 节点不存在或无权限，跳过
        }

        if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) < 0) {
            close(fd);
            continue;
        }
        close(fd);

        name[sizeof(name) - 1] = '\0';   // 确保字符串终止

        if (strcmp(name, target_name) == 0) {
            snprintf(out_path, out_size, "%s", path);
            return 0;
        }
    }

    return -1;
}

int Lux_To_Backlight(double lux){
    if(lux < 50)
        return 10;
    else if(lux < 500)
        return 10+20*(lux-50)/450;
    else if(lux < 2000)
        return 30+20*(lux-500)/1500;
    else if(lux < 5000)
        return 50+20*(lux-2000)/3000;
    else if(lux < 7000)
        return 70+10*(lux-5000)/2000;
    else if(lux < 10000)
        return 80+10*(lux-7000)/3000;
    else 
        return 90+10*(lux-10000)/2000;
}

void *Interaction_Thread(void *arg){
    int key_input_fd=-1, asppro_fd=-1;  // 监视 IIO 事件
    struct iio_event_data iio_event;
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[3];
    int nfds;
    int ret = 0;
    struct input_event key_input_event;
    char str[64] = {0};
    unsigned int valid = 0;
    struct timespec time_now, time_pre;
    __s64 timestamp_iio_pre = 0;
    bool key_is_pressed = false, key_rep_is_reported = false;
    unsigned int asppro_data = 0;

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    ret = InputDev_FindByName(KEY_INPUT_NAME, str, sizeof(str));
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "key input device not found", true, db);
        goto deinit;
    }

    key_input_fd = open(str, O_RDONLY);
    if(key_input_fd < 0){
        ret = key_input_fd;
        HubLog(HUB_LOG_ERROR, "Failed to open key input device", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = key_input_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, key_input_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }
    

    // sprintf(str, ICM20608_PATH_BASE "%d", IIO_GetIdByName(ICM20608_NAME));
    // fd = open(str, O_RDONLY);
    // if(fd < 0){
    //     HubLog(HUB_LOG_ERROR, "Failed to open icm20608 sensor", true, db);
    //     ret = fd;
    //     goto deinit;
    // }

    // ret = ioctl(fd, IIO_GET_EVENT_FD_IOCTL, &iio_event_fd);
    // if (ret < 0) {
    //     perror("Failed to get event fd");
    //     HubLog(HUB_LOG_ERROR, "Failed to get event fd", true, db);
    //     goto deinit;
    // }

    // close(fd);
    // fd = -1;

    event.events = EPOLLIN;
    event.data.fd = iio_event_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, iio_event_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    asppro_fd = open(ASPPRO_PATH, O_RDONLY);
    if(asppro_fd < 0){
        ret = asppro_fd;
        HubLog(HUB_LOG_ERROR, "Failed to open asppro", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = asppro_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, asppro_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }
    
    while(!g_quit){
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 100);
        if(nfds < 0)
            continue;
        
        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLIN) {
                if (key_input_fd == events[i].data.fd) {
                    ret = read(key_input_fd, &key_input_event, sizeof(key_input_event));
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "key_input read error", true, db);
                    else
                        valid |= KEY_INPUT_VALID_MASK;
                }
                else if(iio_event_fd == events[i].data.fd){
                    ret = read(iio_event_fd, &iio_event, sizeof(iio_event));
                    if (ret < 0)
                        HubLog(HUB_LOG_ERROR, "icm20608_tap read error", true, db);
                    else
                        valid |= ACCEL_OVERRUN_VALID_MASK;
                }
                else if(asppro_fd == events[i].data.fd){
                    ret = read(asppro_fd, &asppro_data, sizeof(asppro_data));
                    if (ret < 0)
                        HubLog(HUB_LOG_ERROR, "asppro read error", true, db);
                    else
                        valid |= ASPPRO_READDATA_VALID_MASK;
                }
            }
        }

        if(valid){
            if(valid & KEY_INPUT_VALID_MASK && key_input_event.type == EV_KEY && key_input_event.code == KEY_ENTER){ 
                switch(key_input_event.value){
                    case 1:{
                        key_is_pressed = true;
                        break;
                    }
                    case 2:{
                        if(key_is_pressed && !key_rep_is_reported){ 
                            key_rep_is_reported = true;
                            HubLog(HUB_LOG_INFO, "key long pressed", true, db);
                            HubLog(HUB_LOG_INFO, "key long pressed", false, NULL);
                            if(atomic_load(&g_backlight_on))
                                atomic_store(&g_backlight_on, false);
                            else
                                atomic_store(&g_backlight_on, true);
                        }
                        break;
                    }
                    case 0:{ 
                        if(key_is_pressed && !key_rep_is_reported){
                            HubLog(HUB_LOG_INFO, "key single pressed", true, db);
                            HubLog(HUB_LOG_INFO, "key single pressed", false, NULL);
                        }
                        key_is_pressed = false;
                        key_rep_is_reported = false;
                        break;
                    }
                }
            }

            if(valid & ACCEL_OVERRUN_VALID_MASK){
                if(iio_event.timestamp - timestamp_iio_pre > TAP_DEBOUNCE_NS && iio_event.timestamp - timestamp_iio_pre < TAP_INTERVAL_THRESHOLD_NS){
                    HubLog(HUB_LOG_INFO, "Double Tap", true, db);
                    HubLog(HUB_LOG_INFO, "Double Tap", false, NULL);
                    time_pre.tv_nsec = 0;
                    time_pre.tv_sec = 0;

                    time_t rawtime;
                    struct tm *timeinfo;
                    char path[CJSON_MEMBER_BUF_LEN] = {0};

                    time(&rawtime);
                    timeinfo = localtime(&rawtime);
                    snprintf(path, sizeof(path), ALBUM_DIR "/%04d%02d%02d_%02d%02d%02d.jpg", 
                                                                            timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                                            timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                                            timeinfo->tm_mday,        // 日
                                                                            timeinfo->tm_hour,        // 时
                                                                            timeinfo->tm_min,         // 分
                                                                            timeinfo->tm_sec);        // 秒

                    ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, path, VIDEOD_PARAM_CAPTURE_LOCAL_MODE | VIDEOD_PARAM_START, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to videod: capture local pic", true, db);
                        goto deinit;
                    }
                }
                else if(iio_event.timestamp - timestamp_iio_pre >= TAP_INTERVAL_THRESHOLD_NS){
                    // printf("iio_event.timestamp - timestamp_iio_pre >= 600000000\r\n");
                    clock_gettime(CLOCK_MONOTONIC, &time_pre);
                }
                timestamp_iio_pre = iio_event.timestamp;
            }

            if(valid & ASPPRO_READDATA_VALID_MASK){
                printf("ASPPRO data: 0x%08X\r\n", asppro_data);
            }

            valid = 0;
        }

        if(time_pre.tv_sec != 0){
            clock_gettime(CLOCK_MONOTONIC, &time_now);
            uint64_t time_now_ns = (uint64_t)time_now.tv_sec * (uint64_t)1000000000 + time_now.tv_nsec;
            uint64_t time_pre_ns = (uint64_t)time_pre.tv_sec * (uint64_t)1000000000 + time_pre.tv_nsec;
            // printf("time_now_ns - time_pre_ns == %llu\r\n", time_now_ns - time_pre_ns);
            if(time_now_ns - time_pre_ns > TAP_INTERVAL_THRESHOLD_NS){
                HubLog(HUB_LOG_INFO, "Single Tap", true, db);
                HubLog(HUB_LOG_INFO, "Single Tap", false, NULL);
                time_pre.tv_sec = 0;
                time_pre.tv_nsec = 0;
            }
        }
    }
deinit:
    g_quit = 1;

    if(iio_event_fd >= 0)
        close(iio_event_fd);
    if(key_input_fd >= 0)
        close(key_input_fd);
    
    HubLog(HUB_LOG_WARN, "hubcore interaction thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "hubcore interaction thread exit", true, db);

    return((void *)ret);
}

static int MQTT_FindDBIndex(sqlite3 *db, int *id){
    int ret = 0;
    const char *sql =
        "SELECT id FROM " SQLITE_SENSOR_LOG_TABLE_NAME " "
        "WHERE has_sent = 0 "
        "ORDER BY id ASC "
        "LIMIT 1;";

    sqlite3_stmt *stmt = NULL;

    if (!db) {
        return -1;
    }
    
    ret = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        fprintf(stderr, "[SQL Error] prepare first_unsent failed: %s\n", sqlite3_errmsg(db));
        return -2;
    }

    ret = sqlite3_step(stmt);
    if (ret == SQLITE_ROW) {
        *id = sqlite3_column_int64(stmt, 0);
        sqlite3_finalize(stmt);
        /* 后续查询用 WHERE id > last_sent_id，所以这里减 1 把第一条待发记录包含进去 */
        *id = (*id > 0) ? (*id - 1) : 0;
        return 0;
    }

    sqlite3_finalize(stmt);
    if (ret != SQLITE_DONE) {
        fprintf(stderr, "[SQL Error] step first_unsent failed (ret=%d): %s\n", ret, sqlite3_errmsg(db));
        return -3;
    }

    /* 没查到 has_sent = 0：改为当前最大 id（表为空时为 0） */
    sql = "SELECT COALESCE(MAX(id), 0) FROM " SQLITE_SENSOR_LOG_TABLE_NAME ";";

    ret = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        fprintf(stderr, "[SQL Error] prepare max_id failed: %s\n", sqlite3_errmsg(db));
        return -4;
    }

    ret = sqlite3_step(stmt);
    if (ret != SQLITE_ROW) {
        fprintf(stderr, "[SQL Error] step max_id failed (ret=%d): %s\n", ret, sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -5;
    }

    *id = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return 0;
}

int MQTT_RePublish(sqlite3 *db, MQTTClient client, int *start_id)
{
    // "SELECT "
    //     "  id, ts, humidity, temperature, intensity, intensity_ir, "
    //     "  proximity, mq2_percent, blocked, "
    //     "  accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z, icm_temp, "
    //     "  mq2_overrun, has_sent "
    //     "FROM " SQLITE_SENSOR_LOG_TABLE_NAME " "
    //     "WHERE id > ?1 AND has_sent = 0 "
    //     "ORDER BY id ASC "
    //     "LIMIT ?2;";
    const char *sql =
        "SELECT id, ts, humidity, temperature, intensity, intensity_ir, proximity, mq2_percent, blocked, accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z, icm_temp, mq2_overrun "
        "FROM " SQLITE_SENSOR_LOG_TABLE_NAME " "
        "WHERE id > ?1 AND has_sent = 0 "
        "ORDER BY id ASC "
        "LIMIT 1;";

    int id;
    const char *tim;
    SensorDataLocal_t data;
    char payload[CJSON_BUF_LEN];
    sqlite3_stmt *stmt = NULL;
    bool republish = false;
    int ret = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (ret != SQLITE_OK) {
        printf("sqlite3_prepare failed %s\n", sqlite3_errmsg(db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, *start_id);

    /* 每次调用 sqlite3_step(stmt)：
     * - 返回 SQLITE_ROW：表示查到一行数据，可通过 sqlite3_column_* 读取各列；
     * - 返回 SQLITE_DONE：表示结果集已遍历完毕；
     * - 返回其他值：表示查询过程中发生错误。 */
    while ((ret = sqlite3_step(stmt)) == SQLITE_ROW) {
        /* 列索引从 0 开始，对应 SELECT 列表的顺序 */
        id = sqlite3_column_int(stmt, 0);
        tim = sqlite3_column_text(stmt, 1);
        data.humidity = sqlite3_column_double(stmt, 2);
        data.temperature = sqlite3_column_double(stmt, 3);
        data.intensity_clear = sqlite3_column_double(stmt, 4);
        data.intensity_ir = sqlite3_column_int(stmt, 5);
        data.proximity = sqlite3_column_int(stmt, 6);
        data.mq2_percent = sqlite3_column_int(stmt, 7);
        data.blocked = sqlite3_column_int(stmt, 8);
        data.accel_x = sqlite3_column_double(stmt, 9);
        data.accel_y = sqlite3_column_double(stmt, 10);
        data.accel_z = sqlite3_column_double(stmt, 11);
        data.gyro_x = sqlite3_column_double(stmt, 12);
        data.gyro_y = sqlite3_column_double(stmt, 13);
        data.gyro_z = sqlite3_column_double(stmt, 14);
        data.icm_temp = sqlite3_column_double(stmt, 15);
        data.mq2_overrun = sqlite3_column_int(stmt, 16);

        ret = CJson_SensorPack(payload, sizeof(payload), &data, tim);
        if(ret < 0){
            sqlite3_finalize(stmt);
            return ret;
        }

        ret = MQTT_Publish(client, MQTT_TELEMETRY_TOPIC, payload);
        if(ret < 0){
            sqlite3_finalize(stmt);
            return ret;
        }

        republish = true;
    }

    if (ret != SQLITE_DONE) {
        printf("sqlite3_step query failed %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -2;
    }

    sqlite3_finalize(stmt);

    if(republish){
        sql =
            "UPDATE " SQLITE_SENSOR_LOG_TABLE_NAME " "
            "SET has_sent = 1 "
            "WHERE id = ?1;";

        ret = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        if (ret != SQLITE_OK) {
            fprintf(stderr, "sqlite3_prepare failed %s\n", sqlite3_errmsg(db));
            return -3;
        }

        sqlite3_bind_int(stmt, 1, id);

        ret = sqlite3_step(stmt);
        if (ret != SQLITE_DONE) {
            fprintf(stderr, "update failed: %s\r\n", sqlite3_errmsg(db));
            sqlite3_finalize(stmt);
            return -4;
        }

        int changed = sqlite3_changes(db);
        sqlite3_finalize(stmt);

        if (changed == 0) {
            fprintf(stderr, "no match\r\n");
            return -5;
        }

        *start_id = id;

        return 1;
    }

    return 0;
}

/* 读取标准 jpg 文件并转为 Base64 字符串，返回字符串长度（不含 '\0'），失败返回 -1 */
static int Base64_Convert(const char *path, char **out_b64) {
    static const char b64_map[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        perror("open");
        return -1;
    }

    // 获取文件大小
    struct stat st;
    if (fstat(fd, &st) < 0 || st.st_size <= 0) {
        perror("fstat");
        close(fd);
        return -1;
    }
    size_t len = (size_t)st.st_size;

    // 读出整个 jpg 数据
    uint8_t *buf = malloc(len);
    if (!buf) {
        perror("malloc");
        close(fd);
        return -1;
    }
    ssize_t r = read(fd, buf, len);
    close(fd);
    if (r != (ssize_t)len) {
        perror("read");
        free(buf);
        return -1;
    }

    // 计算 Base64 长度并分配内存（+1 留给 '\0'）
    size_t b64_len = 4 * ((len + 2) / 3);
    char *b64 = malloc(b64_len + 1);
    if (!b64) {
        perror("malloc b64");
        free(buf);
        return -1;
    }

    // 每 3 字节转 4 个 Base64 字符
    size_t i = 0, j = 0;
    while (i + 2 < len) {
        uint32_t v = ((uint32_t)buf[i] << 16) |
                     ((uint32_t)buf[i + 1] << 8) |
                     ((uint32_t)buf[i + 2]);
        b64[j++] = b64_map[(v >> 18) & 0x3F];
        b64[j++] = b64_map[(v >> 12) & 0x3F];
        b64[j++] = b64_map[(v >> 6) & 0x3F];
        b64[j++] = b64_map[v & 0x3F];
        i += 3;
    }

    // 尾部不足 3 字节补 '='
    if (i < len) {
        uint32_t v = (uint32_t)buf[i] << 16;
        if (i + 1 < len) {
            v |= (uint32_t)buf[i + 1] << 8;
        }
        b64[j++] = b64_map[(v >> 18) & 0x3F];
        b64[j++] = b64_map[(v >> 12) & 0x3F];
        b64[j++] = (i + 1 < len) ? b64_map[(v >> 6) & 0x3F] : '=';
        b64[j++] = '=';
    }

    b64[j] = '\0';
    free(buf);

    *out_b64 = b64;
    return (int)j;
}

void MQTT_ConnectLost(void* context, char* cause){
    atomic_store(&g_mqtt_online, false);
    HubLog(HUB_LOG_WARN, "MQTT Client Connection Lost", true, db);
    HubLog(HUB_LOG_WARN, "MQTT Client Connection Lost", false, NULL);
}

int MQTT_MessageCallback(void *context, char *topicName, int topicLen, MQTTClient_message *message) {
    char *payload = message->payload;
    int ret;
    struct sockaddr_un socket_addr = {0};

    // HubLog(HUB_LOG_DEBUG, "MQTT_MessageCallback", false, NULL);
    socket_addr.sun_family = AF_UNIX;
    if(strstr(payload, VIDEOD_CAMERA_OBJECT_NAME) || strstr(payload, VIDEOD_VIDEO_OBJECT_NAME) || strstr(payload, VIDEOD_VIDEO_RECORD_OBJECT_NAME)){
        strncpy(socket_addr.sun_path, VIDEOD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);
        // printf("payload: %s\r\n", payload);
    }
    else if(strstr(payload, VIDEOD_AUDIO_OBJECT_NAME) || (strstr(payload, CTRLD_LIGHTSTRIP_OBJECT_NAME) && strstr(payload, CTRLD_ACTION_SET_VALUE))){
        strncpy(socket_addr.sun_path, GUID_CMD_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);
    }
    else{
        MQTTClient_freeMessage(&message);
        MQTTClient_free(topicName);
        return 1;
    }
    ret = sendto(hubcore_socket_fd, payload, strlen(payload), 0, (struct sockaddr *)&socket_addr, sizeof(socket_addr));
    if(ret < 0){
        perror("sendto error");
        HubLog(HUB_LOG_ERROR, "sendto error", true, db);
    }

    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

void *MQTT_Thread(void *arg){
    int ret = 0;
    struct timespec time_now, time_pre;
    MQTTClient mqtt_client = NULL;
    char cjson_str[CJSON_BUF_LEN] = {0};
    int db_start_id = 0;

    ret = MQTT_FindDBIndex(db, &db_start_id);
    if(ret < 0){
        HubLog(HUB_LOG_WARN, "MQTTClient find db index failed", true, db);
        HubLog(HUB_LOG_WARN, "MQTTClient find db index failed", false, NULL);
        goto deinit;
    }

    while(!g_quit){
        if(atomic_load(&g_mqtt_online)){
            // ret = CJson_SensorPack(cjson_str, sizeof(cjson_str), &sensor_data, NULL);
            // if(ret < 0)
            //     HubLog(HUB_LOG_ERROR, "CJson_SensorPack failed", true, db);
            // else {
            //     ret = MQTT_Publish(mqtt_client, MQTT_TELEMETRY_TOPIC, cjson_str);
            //     if(ret < 0){
            //         HubLog(HUB_LOG_ERROR, "MQTT_Publish failed", true, db);
            //         HubLog(HUB_LOG_ERROR, "MQTT_Publish failed", false, NULL);
            //     }
            //     else
            //         has_sent = 1;
                
            // }
            ret = MQTT_RePublish(db, mqtt_client, &db_start_id);
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "MQTT_RePublish failed", true, db);
                HubLog(HUB_LOG_WARN, "MQTT_RePublish failed", false, NULL);
            }
            else if(ret > 0)
                continue;
            
            if(atomic_load(&g_mqtt_send_pic)){
                int len;
                char *base64_payload;
                atomic_store(&g_mqtt_send_pic, false);
                len = Base64_Convert(MQTT_PIC_CAPTURE_PATH, &base64_payload);
                if(len >= 0){
                    ret = MQTT_Publish(mqtt_client, MQTT_TELEMETRY_PIC_TOPIC, base64_payload);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "MQTT_Publish failed", true, db);
                        HubLog(HUB_LOG_WARN, "MQTT_Publish failed", false, NULL);
                    }
                }
                else{
                    HubLog(HUB_LOG_WARN, "Base64_Convert failed", true, db);
                    HubLog(HUB_LOG_WARN, "Base64_Convert failed", false, NULL);
                }
                free(base64_payload);
            }
        }
        else{
            HubLog(HUB_LOG_INFO, "MQTTClient Connecting...", false, NULL);
            ret = MQTTClient_Connect(&mqtt_client, MQTT_ConnectLost, MQTT_MessageCallback, NULL);
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "MQTTClient connect failed", true, db);
                HubLog(HUB_LOG_WARN, "MQTTClient connect failed", false, NULL);
            }
            else{
                atomic_store(&g_mqtt_online, true);
                HubLog(HUB_LOG_INFO, "MQTTClient connect ok", true, db);
                HubLog(HUB_LOG_INFO, "MQTTClient connect ok", false, NULL);
                ret = MQTTClient_subscribe(mqtt_client, MQTT_CMD_TOPIC, MQTT_QOS);
                if(ret != MQTTCLIENT_SUCCESS){
                    HubLog(HUB_LOG_WARN, "MQTTClient subscribe failed", true, db);
                    HubLog(HUB_LOG_WARN, "MQTTClient subscribe failed", false, NULL);
                }
            }
        }

        sleep(SENSOR_TO_DB_1S_COUNTS / 5);
    }
deinit:
    g_quit = 1;
    
    if(mqtt_client){
        MQTTClient_DisConnect(&mqtt_client);
    }

    HubLog(HUB_LOG_WARN, "hubcore mqtt thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "hubcore mqtt thread exit", true, db);

    return((void *)ret);
}

/*
 * 配置 ALSA 混音器指定控件的音量（百分比 0~100）。
 * card_name : 声卡名，例如 "hw:0"
 * selem_name: 简单混音器控件名，例如 "Master"、"PCM"、"DAC"、"Lineout"（可用 amixer -c X controls 查看）
 * percent   : 0 ~ 100
 */
static int set_mixer_volume_percent(const char *card_name, const char *selem_name, int percent) {
    if (percent < 0)   percent = 0;
    if (percent > 100) percent = 100;

    snd_mixer_t *mixer = NULL;
    snd_mixer_selem_id_t *sid = NULL;
    long min_vol = 0, max_vol = 0, target_vol = 0;
    int ret = 0;

    /* 1. 打开并初始化混音器句柄 */
    ret = snd_mixer_open(&mixer, 0);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_open failed: %s\r\n", snd_strerror(ret));
        return ret;
    }

    ret = snd_mixer_attach(mixer, card_name);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_attach %s failed: %s\r\n", card_name, snd_strerror(ret));
        goto out_close;
    }

    ret = snd_mixer_selem_register(mixer, NULL, NULL);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_selem_register failed: %s\r\n", snd_strerror(ret));
        goto out_close;
    }

    ret = snd_mixer_load(mixer);
    if (ret < 0) {
        printf("[Mixer] snd_mixer_load failed: %s\r\n", snd_strerror(ret));
        goto out_close;
    }

    /* 2. 查找目标控件 */
    ret = snd_mixer_selem_id_malloc(&sid);
    if (!sid || ret < 0) {
        printf("[Mixer] snd_mixer_selem_id_malloc failed\r\n");
        goto out_close;
    }
    snd_mixer_selem_id_set_index(sid, 0);
    snd_mixer_selem_id_set_name(sid, selem_name);

    snd_mixer_elem_t *elem = snd_mixer_find_selem(mixer, sid);
    if (!elem) {
        printf("[Mixer] snd_mixer_find_selem failed: %s\n", selem_name);
        ret = -ENODEV;
        goto out_sid;
    }

    /* 3. 获取音量范围并按百分比映射写入（所有声道同步设置） */
    if (snd_mixer_selem_has_playback_volume(elem)) {
        snd_mixer_selem_get_playback_volume_range(elem, &min_vol, &max_vol);
        if (max_vol > min_vol) {
            target_vol = min_vol + ((max_vol - min_vol) * percent) / 100;
        } else {
            target_vol = min_vol;
        }
        ret = snd_mixer_selem_set_playback_volume_all(elem, target_vol);
        if (ret < 0) {
            printf("[Mixer] %s set_playback_volume failed: %s\n", selem_name, snd_strerror(ret));
            goto out_sid;
        }
    }

    ret = 0;
out_sid:
    snd_mixer_selem_id_free(sid);
out_close:
    snd_mixer_close(mixer);
    return ret;
}

#define ICM_TRIGGER_CHANNEL_ENABLE(id, x, str_enable)   \
        sprintf(path, IIO_DEVICES_PATH_BASE "iio:device%d/" x, id); \
        fd = open(path, O_WRONLY); \
        if(fd < 0) \
            return fd; \
        ret = write(fd, str_enable, 1); \
        if(ret < 0){ \
            close(fd); \
            return ret; \
        } \
        ret = close(fd); \
        if(ret < 0) \
            return ret;

int ICM20608_TriggerEnable(const char *device_name){
    char path[256];
    int fd, ret;
    int id = IIO_GetIdByName(device_name);

    sprintf(path, IIO_DEVICES_PATH_BASE "iio:device%d/buffer/length", id);
    fd = open(path, O_WRONLY);
    if(fd >= 0){
        write(fd, "8", 1);
        close(fd);
    }

    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_x_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_y_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_z_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_x_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_y_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_z_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_temp_en", "1");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_timestamp_en", "1");

    ICM_TRIGGER_CHANNEL_ENABLE(id, "buffer/enable", "1");

    return 0;
}

int ICM20608_TriggerDisable(const char *device_name){
    char path[256];
    int fd, ret;
    int id = IIO_GetIdByName(device_name);

    ICM_TRIGGER_CHANNEL_ENABLE(id, "buffer/enable", "0");

    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_x_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_y_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_accel_z_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_x_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_y_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_anglvel_z_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_temp_en", "0");
    ICM_TRIGGER_CHANNEL_ENABLE(id, "scan_elements/in_timestamp_en", "0");

    return 0;
}

void * Poll_Thread(void *arg){
    // int iio_event_fd;  // 监视 IIO 事件
    // struct iio_event_data iio_event;
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[1];
    int nfds;
    char str[64];

    struct {
        int16_t raw_data[7];
        int64_t timestamp   __attribute__((aligned(8)));
    } icm20608_data = {0};
    int ret = 0;
    unsigned int valid = 0;

    if (epoll_fd == -1) {
        perror("epoll_create");
        HubLog(HUB_LOG_ERROR, "Failed to create epoll", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    if(fd_icm20608 >= 0){
        event.events = EPOLLIN;
        event.data.fd = fd_icm20608;  // fd 是需要监视的文件描述符
        ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd_icm20608, &event);
        if(ret < 0){
            perror("epoll_ctl");
            HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
            goto deinit;
        }
    } 

    // ret = ioctl(fd_icm20608, IIO_GET_EVENT_FD_IOCTL, &iio_event_fd);
    // if (ret == -1) {
    //     perror("Failed to get event fd");
    // }
    // else {
    //     event.events = EPOLLIN;
    //     event.data.fd = iio_event_fd;  // fd 是需要监视的文件描述符
    //     epoll_ctl(epoll_fd, EPOLL_CTL_ADD, iio_event_fd, &event);
    // }

    ret = ICM20608_TriggerEnable(ICM20608_NAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to enable trigger", true, db);
        goto deinit;
    }

    while(!g_quit){
        // static int write_count = 0;
        // if(++write_count % 100 == 0)
        //     printf("Poll_Thread before epoll running\n", ret);

        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 500);
        if(nfds <= 0)
            continue;

        // if(write_count % 100 == 0)
        //     printf("Poll_Thread epoll running\n", ret);

        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLIN) {
                if (fd_icm20608 == events[i].data.fd) {
                    ret = read(fd_icm20608, &icm20608_data, sizeof(icm20608_data));
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "icm20608 read error", true, db);
                    else
                        valid |= ICM20608_ALL_VALID_MASK;
                }
                // else if(iio_event_fd == events[i].data.fd){
                //     ret = read(iio_event_fd, &iio_event, sizeof(iio_event));
                //     if (ret < 0)
                //         printf("iio_event read error\r\n");
                //     else
                //         valid |= ICM20608_EVENT_VALID_MASK;
                // }
            }
        }

        // if(write_count % 100 == 0)
        //     printf("Poll_Thread running\n", ret);

        Sensor_Lock(sensor_data_shared);

        // if(write_count % 100 == 0)
        //     printf("lock\n", ret);

        sensor_data_shared->valid |= valid;
        sensor_data_shared->accel_x_raw = icm20608_data.raw_data[0];
        sensor_data_shared->accel_y_raw = icm20608_data.raw_data[1];
        sensor_data_shared->accel_z_raw = icm20608_data.raw_data[2];
        sensor_data_shared->gyro_x_raw = icm20608_data.raw_data[3];
        sensor_data_shared->gyro_y_raw = icm20608_data.raw_data[4];
        sensor_data_shared->gyro_z_raw = icm20608_data.raw_data[5];
        sensor_data_shared->temp_raw = icm20608_data.raw_data[6];
        sensor_data_shared->icm_raw_timestamp = icm20608_data.timestamp;
        valid = sensor_data_shared->valid;

        Sensor_UnLock(sensor_data_shared);

        // if(write_count % 100 == 0)
        //     printf("unlock\n", ret);

        // if(valid){
        //     ret = write(sensor_pipe_fd, "1", 1);
        //     if(ret < 0){
        //         HubLog(HUB_LOG_ERROR, "Failed to write to pipe", true, db);
        //         continue;
        //     }
        //     valid = 0;
        // }
    }
deinit:
    g_quit = 1;
    ret = ICM20608_TriggerDisable(ICM20608_NAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to disable trigger", true, db);
    }
    // close(iio_event_fd);
    // close(fd_icm20608);
    
    HubLog(HUB_LOG_WARN, "hubcore poll thread exit", false, NULL);
    HubLog(HUB_LOG_WARN, "hubcore poll thread exit", true, db);

    return((void *)ret);
}

int main(void){
    int epoll_fd = epoll_create1(0);
    struct epoll_event event;
    struct epoll_event events[EPOLL_NUM];
    int nfds;
    int ret=0, flag;
    int sensor_pipe_fd = -1;
    char sensor_dataready = 0;
    struct sigaction sa = {0};
    struct sockaddr_un socket_addr = {0};
    char cjson_str[CJSON_BUF_LEN] = {0}, object_name[CJSON_MEMBER_BUF_LEN] = {0}, action_name[CJSON_MEMBER_BUF_LEN] = {0};
    int cjson_param;
    bool cjson_is_ret;
    int socket_get_flag = 0, socket_addr_len;
    struct timespec time_now, time_pre;
    unsigned int heartbeats = 0;
    char str[128];
    int counter_sensor_to_db = SENSOR_TO_DB_1S_COUNTS;
    pthread_t pthread=0, mqtt_pthread=0, icm_poll_pthread=0;
    bool auto_backlight = true;
    int manual_backlight = 50;
    int asrpro_fd=-1;

    sleep(3);   // 如果是被杀死重启，等待 3s 保证上一个被杀死的进程完全退出

    HubLog_Init(HUBCORE_APPNAME);

    HubLog(HUB_LOG_INFO, "SQLite Init...", false, NULL);
    ret = DB_Init(DATABASE_PATH, &db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to init database", false, NULL);
        goto deinit;
    }

    ret = DB_CreatTables(db);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to create tables", false, NULL);
        goto deinit;
    }

    sleep(2);
    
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
        HubLog(HUB_LOG_ERROR, "epoll_create", true, db);
        ret = epoll_fd;
        goto deinit;
    }

    // 打开传感器共享内存
    sensor_data_shared = (SensorData_t *)Shm_Attach(SENSOR_DATA_SHM_NAME, sizeof(SensorData_t));
    if(!sensor_data_shared){
        HubLog(HUB_LOG_ERROR, "Failed to attach shared memory", true, db);
        ret = -1;
        goto deinit;
    }

    // 创建 sensord 使用的 pipe
    ret = mkfifo(SENSORD_PIPE_PATHNAME, 0666);
    if(ret < 0 && errno != EEXIST){
        perror("mkfifo");
        HubLog(HUB_LOG_ERROR, "mkfifo, creat pipe", true, db);
        goto deinit;
    }

    // 创建 mqtt 上报线程
    ret = pthread_create(&mqtt_pthread, NULL, MQTT_Thread, NULL);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to create mqtt_pthread", true, db);
        goto deinit;
    }

    usleep(100000);

    // 扫描各个传感器文件
    IIO_ScanDevices(&sensor_status);

    sprintf(str, ICM20608_PATH_BASE "%d", IIO_GetIdByName(ICM20608_NAME));
    
    fd_icm20608 = open(str, O_RDONLY);
    
    if(fd_icm20608 < 0){
        HubLog(HUB_LOG_ERROR, "Failed to open icm20608 sensor", true, db);
        HubLog(HUB_LOG_ERROR, "Failed to open icm20608 sensor", false, NULL);
        ret = fd_icm20608;
        goto deinit;
    }
    /* 防止 fork 后 exec 继承 */
    int icm_fd_flags  = fcntl(fd_icm20608, F_GETFD);
    if (icm_fd_flags >= 0)
        fcntl(fd_icm20608, F_SETFD, icm_fd_flags | FD_CLOEXEC);

    
    ret = ioctl(fd_icm20608, IIO_GET_EVENT_FD_IOCTL, &iio_event_fd);
    if (ret < 0) {
        perror("Failed to get event fd");
        HubLog(HUB_LOG_ERROR, "Failed to get event fd", true, db);
        goto deinit;
    }

    /* 防止 fork 后 exec 继承 */
    icm_fd_flags  = fcntl(iio_event_fd, F_GETFD);
    if (icm_fd_flags >= 0)
        fcntl(iio_event_fd, F_SETFD, icm_fd_flags | FD_CLOEXEC);

    // 创建线程专门查询突发事件
    ret = pthread_create(&pthread, NULL, Interaction_Thread, NULL);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to create thread", true, db);
        goto deinit;
    }

    ret = ICM20608_TriggerDisable(ICM20608_NAME);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to disable trigger", true, db);
    }
    ret = pthread_create(&icm_poll_pthread, NULL, Poll_Thread, NULL);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to create thread", true, db);
        goto deinit;
    }

    //如果套接字文件存在，删除套接字文件
    unlink(HUBCORE_SOCKET_PATHNAME);
    //创建 hubcore socket
    hubcore_socket_fd = socket(AF_UNIX, SOCK_DGRAM, 0);    // AF_UNIX 也可以
    if (hubcore_socket_fd < 0) {
        perror("socket error");
        HubLog(HUB_LOG_ERROR, "creat socket", true, db);
        ret = hubcore_socket_fd;
        goto deinit;
    }
    //初始化信息
    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, HUBCORE_SOCKET_PATHNAME, sizeof(socket_addr.sun_path)-1);    //server.socket此时还不存在

    //绑定
    ret = bind(hubcore_socket_fd, (struct sockaddr *)&socket_addr, sizeof(socket_addr));    // 绑定成功，server.socket这个文件就会被创建
    if (ret < 0) {
        perror("bind error");
        HubLog(HUB_LOG_ERROR, "bind socket", true, db);
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = hubcore_socket_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, hubcore_socket_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    ret = ForkAndExec(GUID_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec guid", true, db);
    }
    // else if(ret > 0){
    //     nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), HEARTBEAT_TIMEOUT_SECONDS * 1000 * RESTART_WAIT_MULTIPLIER);
    //     if(nfds <= 0){
    //         HubLog(HUB_LOG_ERROR, "cannot wait for guid start", true, db);
    //         HubLog(HUB_LOG_ERROR, "cannot wait for guid start", false, NULL);
    //         if(kill(ret, SIGTERM) < 0){
    //             HubLog(HUB_LOG_ERROR, "cannot kill guid", true, db);
    //             HubLog(HUB_LOG_ERROR, "cannot kill guid", false, NULL);
    //         }
    //         goto deinit;
    //     }
    //     if (events[0].events & EPOLLIN && hubcore_socket_fd == events[0].data.fd) {
    //         ret = recvfrom(hubcore_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
    //         if(ret < 0 || strcmp(cjson_str, GUID_INIT_DONE) != 0){
    //             HubLog(HUB_LOG_ERROR, "guid init err", true, db);
    //             HubLog(HUB_LOG_ERROR, "guid init err", false, NULL);
    //             if(kill(ret, SIGTERM) < 0){
    //                 HubLog(HUB_LOG_ERROR, "cannot kill guid", true, db);
    //                 HubLog(HUB_LOG_ERROR, "cannot kill guid", false, NULL);
    //             }
    //             goto deinit;
    //         }
    //     }
    //     else{
    //         HubLog(HUB_LOG_ERROR, "guid init err", true, db);
    //         HubLog(HUB_LOG_ERROR, "guid init err", false, NULL);
    //         if(kill(ret, SIGTERM) < 0){
    //             HubLog(HUB_LOG_ERROR, "cannot kill guid", true, db);
    //             HubLog(HUB_LOG_ERROR, "cannot kill guid", false, NULL);
    //         }
    //         goto deinit;
    //     }
    // }

        // static int write_count = 0;
        // if(++write_count % 500 == 0)
        //     printf("HubCore_Thread running\n", ret);
            

    ret = ForkAndExec(WATCHDOGD_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec watchdogd", true, db);
    }

    ret = ForkAndExec(CTRLD_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec ctrld", true, db);
    }

    ret = ForkAndExec(SENSORD_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec sensord", true, db);
    }

    ret = ForkAndExec(VIDEOD_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec videod", true, db);
    }

    ret = ForkAndExec(OTAAGENT_APPNAME, true);
    if(ret < 0){
        HubLog(HUB_LOG_ERROR, "Failed to fork and exec otaagent", true, db);
    }

    // 等待 sensord 写端连接
    sensor_pipe_fd = open(SENSORD_PIPE_PATHNAME, O_RDONLY);
    if(sensor_pipe_fd < 0){
        HubLog(HUB_LOG_ERROR, "open sensord pipe failed", true, db);
        ret = sensor_pipe_fd;
        goto deinit;
    }

    flag = fcntl(sensor_pipe_fd, F_GETFL);
    ret = fcntl(sensor_pipe_fd, F_SETFL, flag | O_NONBLOCK);
    if(ret < 0){
        HubLog(HUB_LOG_WARN, "Failed to set pipe non-blocking", true, db);
    }

    event.events = EPOLLIN;
    event.data.fd = sensor_pipe_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sensor_pipe_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    asrpro_fd = open(ASPPRO_PATH, O_RDONLY);
    if(asrpro_fd < 0){
        HubLog(HUB_LOG_ERROR, "open asrpro failed", true, db);
        ret = asrpro_fd;
        goto deinit;
    }

    event.events = EPOLLIN;
    event.data.fd = asrpro_fd;  // fd 是需要监视的文件描述符
    ret = epoll_ctl(epoll_fd, EPOLL_CTL_ADD, asrpro_fd, &event);
    if(ret < 0){
        perror("epoll_ctl");
        HubLog(HUB_LOG_ERROR, "epoll_ctl", true, db);
        goto deinit;
    }

    usleep(100000);

    // ret = CJson_SocketSend(VIDEOD_VIDEO_RECORD_OBJECT_NAME, "/root/record.mp4", VIDEOD_PARAM_START, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
    // if(ret < 0){
    //     printf("Failed to send ctrld set scale\r\n");
    //     goto deinit;
    // }
    // printf("Capture start...\r\n");


    clock_gettime(CLOCK_MONOTONIC, &time_pre);

    while(!g_quit){
        nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 500);
        if(nfds < 0)
            continue;

        // static int write_count = 0;
        // if(++write_count % 500 == 0)
        //     printf("HubCore_Thread running\n", ret);
        
        for (int i = 0; i < nfds; i++) {
            if (events[i].events & EPOLLIN) {
                if (sensor_pipe_fd == events[i].data.fd) {
                    ret = read(sensor_pipe_fd, &sensor_dataready, sizeof(sensor_dataready));
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "sensor pipe read error", true, db);

                }
                else if (hubcore_socket_fd == events[i].data.fd) { 
                    ret = recvfrom(hubcore_socket_fd, cjson_str, sizeof(cjson_str)-1, 0, (struct sockaddr *)&socket_addr, &socket_addr_len);
                    if(ret <= 0){
                        perror("recvfrom error");
                        HubLog(HUB_LOG_ERROR, "recvfrom socket error", true, db);
                    } 
                    else {
                        cjson_str[ret] = '\0';
                        socket_get_flag = 1;
                    }
                }
                if (asrpro_fd == events[i].data.fd) {
                    unsigned int cmd, value;
                    ret = read(asrpro_fd, &cmd, sizeof(cmd));
                    // printf("asrpro cmd: 0x%X\r\n", cmd);
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "sensor pipe read error", true, db);
                    else {
                        if((cmd & ASPPRO_CMD_TYPE_MASK) == ASPPRO_CMD_LIGHTSTRIP_ON){
                            value = cmd & ASPPRO_CMD_VALUE_MASK;
                            if(value)
                                ret = CJson_SocketSend(CTRLD_LIGHTSTRIP_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, '1', false, hubcore_socket_fd, GUID_CMD_SOCKET_PATHNAME);
                            else
                                ret = CJson_SocketSend(CTRLD_LIGHTSTRIP_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, '0', false, hubcore_socket_fd, GUID_CMD_SOCKET_PATHNAME);

                            if(ret < 0){
                                HubLog(HUB_LOG_WARN, "Failed to send to guid_cmd socket", true, db);
                            }
                        }
                        else if((cmd & ASPPRO_CMD_TYPE_MASK) == ASPPRO_CMD_MUSIC_ON){
                            value = cmd & ASPPRO_CMD_VALUE_MASK;
                            if(value)
                                ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "", VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_RESUME, false, hubcore_socket_fd, GUID_CMD_SOCKET_PATHNAME);
                            else
                                ret = CJson_SocketSend(VIDEOD_AUDIO_OBJECT_NAME, "", VIDEOD_PARAM_PLAY_MODE | VIDEOD_PARAM_PAUSE, false, hubcore_socket_fd, GUID_CMD_SOCKET_PATHNAME);

                            if(ret < 0){
                                HubLog(HUB_LOG_WARN, "Failed to send to guid_cmd socket", true, db);
                            }
                        }
                        else if((cmd & ASPPRO_CMD_TYPE_MASK) == ASPPRO_CMD_CAMERA_CAPTURE){
                            time_t rawtime;
                            struct tm *timeinfo;
                            char img_path[CJSON_MEMBER_BUF_LEN];

                            time(&rawtime);
                            timeinfo = localtime(&rawtime);
                            snprintf(img_path, sizeof(img_path), "%s%04d%02d%02d_%02d%02d%02d.jpg", VIDEOD_CAMERA_ACTION_PIC_PATH,
                                                                                            timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                                                            timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                                                            timeinfo->tm_mday,        // 日
                                                                                            timeinfo->tm_hour,        // 时
                                                                                            timeinfo->tm_min,         // 分
                                                                                            timeinfo->tm_sec);        // 秒
                            ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, img_path, VIDEOD_PARAM_CAPTURE_LOCAL_MODE | VIDEOD_PARAM_START, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                            if(ret < 0){
                                HubLog(HUB_LOG_WARN, "Failed to send to guid_cmd socket", true, db);
                            }
                        }
                    }
                }
            }
        }

        if(sensor_dataready){
            ret = Sensor_UpdateData();
            if(ret < 0)
                goto deinit;
            sensor_dataready = 0;

            if(sensor_data.first_blocked && sensor_data.blocked){
                HubLog(HUB_LOG_WARN, "Barrier Detected", true, db);
                // HubLog(HUB_LOG_WARN, "Barrier Detected", false, NULL);
                sensor_data.first_blocked = false;
                
                ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, MQTT_PIC_CAPTURE_PATH, VIDEOD_PARAM_CAPTURE_HIGH_Q_MODE | VIDEOD_PARAM_START, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "Failed to send to videod: capture highq pic", true, db);
                }
            }
        }

        if(socket_get_flag){
            socket_get_flag = 0;

            ret = CJson_Parse_Socket(object_name, action_name, &cjson_param, &cjson_is_ret, CJSON_MEMBER_BUF_LEN, cjson_str);
            if(ret < 0){
                HubLog(HUB_LOG_WARN, "CJson_Parse_Socket error", true, db);
            }
            else if(!cjson_is_ret){
                /* 待施工 */
                if(strcmp(CTRLD_BACKLIGHT_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_AUTO, action_name) == 0){
                    auto_backlight = !!cjson_param;
                }
                else if(strcmp(CTRLD_BACKLIGHT_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_VALUE, action_name) == 0){
                    if(cjson_param >= 0 && cjson_param <= 100){
                        manual_backlight = cjson_param;
                        ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                        if(ret < 0){
                            HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                        }
                    }
                }
                else if(strcmp(HEADPHONE_VOICE_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_VALUE, action_name) == 0){
                    set_mixer_volume_percent(AUDIO_CARD_MIXER_CONTROL, AUDIO_MIXER_OUTPUT1_VOLUME_NAME, cjson_param);
                }
                else if(strcmp(SPEAKER_VOICE_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_VALUE, action_name) == 0){
                    set_mixer_volume_percent(AUDIO_CARD_MIXER_CONTROL, AUDIO_MIXER_OUTPUT2_VOLUME_NAME, cjson_param);
                }
                else if(strcmp(CTRLD_LIGHTSTRIP_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_VALUE, action_name) == 0){
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                    }
                }
                else if(strcmp(CTRLD_ASPPRO_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SEND_COMMAND, action_name) == 0){
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                    }
                }
                else if(strcmp(CTRLD_MQ2_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_THRESHOLD, action_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    sensor_data.mq2_overrun = false;
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                    }
                }
                else if(strcmp(CTRLD_BEEP_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_INTERVAL_MS, action_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                    }
                }
                else if(strcmp(CTRLD_BEEP_OBJECT_NAME, object_name) == 0 && strcmp(CTRLD_ACTION_SET_TIMES, action_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to ctrld", true, db);
                    }
                }
                else if(strcmp(VIDEOD_CAMERA_OBJECT_NAME, object_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to videod", true, db);
                    }
                }
                else if(strcmp(VIDEOD_AUDIO_OBJECT_NAME, object_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to videod", true, db);
                    }
                }
                else if(strcmp(VIDEOD_VIDEO_RECORD_OBJECT_NAME, object_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to videod", true, db);
                    }
                }
                else if(strcmp(VIDEOD_VIDEO_OBJECT_NAME, object_name) == 0){
                    // printf("%s\r\n", cjson_str);
                    ret = CJson_SocketSend(object_name, action_name, cjson_param, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_WARN, "Failed to send to videod", true, db);
                    }
                }
                    
            }
            else{
                if(cjson_param == 0){
                    if(strcmp(VIDEOD_CAMERA_OBJECT_NAME, object_name) == 0 && strcmp(MQTT_PIC_CAPTURE_PATH, action_name) == 0){
                        atomic_store(&g_mqtt_send_pic, true);
                        HubLog(HUB_LOG_INFO, "Capture mqtt picture ok", false, NULL);
                    }
                }
                else {
                    // 后续可考虑加入重发机制
                    snprintf(str, sizeof(str), "object: %s, action: %s failed", object_name, action_name);
                    HubLog(HUB_LOG_WARN, str, true, NULL);
                    HubLog(HUB_LOG_WARN, str, false, NULL);
                }
            }
        }

        clock_gettime(CLOCK_MONOTONIC, &time_now);
        // 1 seconds
        if(time_now.tv_sec - time_pre.tv_sec > 0){
            ret = CJson_SocketSend(WATCHDOGD_OBJECT_HUBCORE_NAME, WATCHDOGD_ACTION_HEARTBEAT, heartbeats++, false, hubcore_socket_fd, WATCHDOGD_SOCKET_PATHNAME);
            if(ret < 0)
                HubLog(HUB_LOG_ERROR, "HeartBeat send failed", true, db);

            // // test
            // while(!g_quit){
            //     nfds = epoll_wait(epoll_fd, events, ARRAYSIZE(events), 500);
            //     if(nfds < 0)
            //         continue;
            // }

            clock_gettime(CLOCK_MONOTONIC, &time_pre);

            static bool backlight_off_first_set = true;
            // Adjust Backlight
            // printf("%.2f Lux\r\n", sensor_data.intensity_clear);
            if(atomic_load(&g_backlight_on)){
                backlight_off_first_set = true;
                if(auto_backlight){
                    ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, Lux_To_Backlight(sensor_data.intensity_clear), false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0){
                        HubLog(HUB_LOG_ERROR, "CJson_SocketSend failed", true, db);
                    }
                }
                else{
                    /* 非自动背光：用上次手动设定的亮度恢复背光 */
                    ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, manual_backlight,
                                            false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                    if(ret < 0)
                        HubLog(HUB_LOG_ERROR, "CJson_SocketSend failed", true, db);
                }
            }
            else if(backlight_off_first_set){
                ret = CJson_SocketSend(CTRLD_BACKLIGHT_OBJECT_NAME, CTRLD_ACTION_SET_VALUE, 0, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_ERROR, "CJson_SocketSend failed", true, db);
                }
                backlight_off_first_set = false;
            }

            static int mq2_k = 10;
            if(sensor_data.mq2_overrun && mq2_k-- <= 0){
                mq2_k = 10;
                HubLog(HUB_LOG_WARN, "MQ2 overrun", true, db);
                ret = CJson_SocketSend(CTRLD_BEEP_OBJECT_NAME, CTRLD_ACTION_RING, 0, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_ERROR, "CJson_SocketSend failed", true, db);
                }
                ret = CJson_SocketSend(CTRLD_ASPPRO_OBJECT_NAME, CTRLD_ACTION_SEND_COMMAND, ASPPRO_CMD_MQ2_OVERRUN, false, hubcore_socket_fd, CTRLD_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "Failed to send to guid_cmd socket", true, db);
                }
                // HubLog(HUB_LOG_WARN, "MQ2 overrun", false, NULL);
                sensor_data.mq2_overrun = 0;
                // printf("MQ2 percent: %d\n", sensor_data.mq2_percent);
                ret = CJson_SocketSend(VIDEOD_CAMERA_OBJECT_NAME, MQTT_PIC_CAPTURE_PATH, VIDEOD_PARAM_CAPTURE_HIGH_Q_MODE | VIDEOD_PARAM_START, false, hubcore_socket_fd, VIDEOD_SOCKET_PATHNAME);
                if(ret < 0){
                    HubLog(HUB_LOG_WARN, "Failed to send to videod: capture highq pic", true, db);
                    goto deinit;
                }
            }

            if(--counter_sensor_to_db <= 0){
                counter_sensor_to_db = SENSOR_TO_DB_1S_COUNTS;
                
                ret = DB_Insert_SensorData(db, &sensor_data, 0);
                if(ret < 0){
                    HubLog(HUB_LOG_ERROR, "DB_Insert_SensorData failed", true, db);
                }
            }
            
            while(waitpid(-1, NULL, WNOHANG) > 0)
                continue;
        }
    }

deinit:
    g_quit = 1;
    int ret_pthread, ret_mqtt_pthread, ret_icm_pthread;

    close(hubcore_socket_fd);
    close(sensor_pipe_fd);
    close(asrpro_fd);
    close(fd_icm20608);

    Shm_Detach(sensor_data_shared, sizeof(SensorData_t));
    
    if(pthread){
        ret_pthread = pthread_join(pthread, NULL);
        if(ret_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_pthread;
        }
    }
    if(icm_poll_pthread){
        ret_icm_pthread = pthread_join(icm_poll_pthread, NULL);
        if(ret_icm_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_icm_pthread;
        }
    }
    if(mqtt_pthread){
        ret_mqtt_pthread = pthread_join(mqtt_pthread, NULL);
        if(ret_mqtt_pthread < 0){
            HubLog(HUB_LOG_ERROR, "Failed to join thread", true, db);
            ret = ret_mqtt_pthread;
        }
    }

    HubLog(HUB_LOG_WARN, "hubcore exit", false, NULL);
    HubLog(HUB_LOG_WARN, "hubcore exit", true, db);
    DB_DeInit(db);
    HubLog_DeInit();
    return ret;
}