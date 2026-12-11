#include "hub_log.h"

/**
 * 辅助函数：执行不需要返回结果集的 SQL（如 PRAGMA、CREATE TABLE、BEGIN/COMMIT）
 * 注意：此函数仅用于静态或非高频控制语句；高频带参数读写请务必使用预编译接口。
 */
static int exec_sql(sqlite3 *db, const char *sql)
{
    char *err_msg = NULL;
    int rc = sqlite3_exec(db, sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[SQL Error] sqlite3_exec %s failed: %s\r\n", sql, err_msg ? err_msg : sqlite3_errmsg(db));
        /* sqlite3_exec 分配的错误信息必须用 sqlite3_free 释放，否则会内存泄漏 */
        if (err_msg) {
            sqlite3_free(err_msg);
        }
        return -1;
    }
    return 0;
}

/**
 * 初始化数据库：打开库文件、设置忙等待超时、开启 WAL 模式并建表
 */
int DB_Init(const char *db_path, sqlite3 **out_db)
{
    sqlite3 *db = NULL;

    /* SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE：不存在则创建，以读写方式打开
     * SQLITE_OPEN_FULLMUTEX：线程安全模式（若单线程运行也可视情况用 NOMUTEX） */
    int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX;
    int rc = sqlite3_open_v2(db_path, &db, flags, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "failed to open data base %s: %s\n", db_path, db ? sqlite3_errmsg(db) : "memory error");
        /* 即使 open 失败，如果 db 非 NULL，也应调用 sqlite3_close 释放句柄 */
        if (db) {
            sqlite3_close(db);
        }
        return -1;
    }

    /* 1. 设置忙等待超时（毫秒）：当数据库被短暂锁定时，自动重试最多 500ms，
     *    而不是立刻返回 SQLITE_BUSY。嵌入式多任务/多进程场景强烈建议设置。 */
    sqlite3_busy_timeout(db, 500);

    /* 2. 开启 WAL 模式：
     *    WAL 模式下会额外生成 <db名>-wal 和 <db名>-shm 文件，所在目录必须可写。
     *    注意：若数据库文件放在掉电易丢数据的 tmpfs 上，WAL 文件丢失会导致未 checkpoint 的数据丢失；
     *    通常应放在持久化存储分区（如 eMMC/NAND 的 ext4/UBIFS 分区）。 */
    if (exec_sql(db, "PRAGMA journal_mode=WAL;") != 0) {
        sqlite3_close(db);
        return -2;
    }

    /* 3. 在 WAL 模式下，NORMAL 同步级别在系统级崩溃时仍能保证数据库不损坏，
     *    同时比 FULL 少很多 fsync 次数，更适合嵌入式存储寿命与性能平衡。 */
    if (exec_sql(db, "PRAGMA synchronous=NORMAL;") != 0) {
        sqlite3_close(db);
        return -3;
    }

    *out_db = db;
    return 0;
}

int DB_CreatTables(sqlite3 *db){
    /* 创建数据表：
     *    - id: 自增主键
     *    - ts_ms: 毫秒时间戳（64位整数用 INTEGER）
     *    - sensor_name: 传感器名称（文本用 TEXT）
     *    - value: 测量值（浮点数用 REAL）
     *    - raw_frame: 原始二进制帧（二进制数据用 BLOB，演示绑定二进制数据） */
    static const table_schema_t tables[] = {
        [0] = {
            .name = SQLITE_SENSOR_LOG_TABLE_NAME,
            .create_sql =
                "CREATE TABLE IF NOT EXISTS " SQLITE_SENSOR_LOG_TABLE_NAME " ("
                "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "  ts TEXT NOT NULL,"
                "  humidity REAL NOT NULL,"
                "  temperature REAL NOT NULL,"
                "  intensity REAL NOT NULL,"
                "  intensity_ir INTEGER NOT NULL,"
                "  proximity INTEGER NOT NULL,"
                "  mq2_percent INTEGER NOT NULL,"
                "  blocked INTEGER NOT NULL,"
                "  accel_x REAL NOT NULL,"
                "  accel_y REAL NOT NULL,"
                "  accel_z REAL NOT NULL,"
                "  gyro_x REAL NOT NULL,"
                "  gyro_y REAL NOT NULL,"
                "  gyro_z REAL NOT NULL,"
                "  icm_temp REAL NOT NULL,"
                "  mq2_overrun INTEGER NOT NULL,"
                "  has_sent INTEGER NOT NULL"
                ");",
            .init_sql = NULL
        },
        [1] = {
            .name = SQLITE_EVENT_LOG_TABLE_NAME,
            .create_sql =
                "CREATE TABLE IF NOT EXISTS " SQLITE_EVENT_LOG_TABLE_NAME " ("
                "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "  ts TEXT NOT NULL,"
                "  level TEXT NOT NULL,"
                "  process TEXT NOT NULL,"
                "  content TEXT"
                ");",
            .init_sql = NULL
        },
        [2] = {
            .name = SQLITE_DEVICE_STATUS_TABLE_NAME,
            .create_sql =
                "CREATE TABLE IF NOT EXISTS " SQLITE_DEVICE_STATUS_TABLE_NAME " ("
                "  object TEXT NOT NULL,"
                "  action TEXT NOT NULL,"
                "  param INTEGER NOT NULL,"
                "  PRIMARY KEY (object, action)"
                ");",
            /* 只有对应 key 尚不存在时才写入默认值；已有配置不会被覆盖 */
            .init_sql =
                "INSERT OR IGNORE INTO " SQLITE_DEVICE_STATUS_TABLE_NAME " (object, action, param) VALUES"
                "  ('" CTRLD_INTENSITY_SCALE_OBJECT_NAME "', '" CTRLD_ACTION_SET_SCALE "', 0),"
                "  ('" CTRLD_PROXIMITY_SCALE_OBJECT_NAME "', '" CTRLD_ACTION_SET_SCALE "', 0),"
                "  ('" CTRLD_ACCEL_SCALE_OBJECT_NAME "', '" CTRLD_ACTION_SET_SCALE "', 0),"
                "  ('" CTRLD_ANGLVEL_SCALE_OBJECT_NAME "', '" CTRLD_ACTION_SET_SCALE "', 0),"
                "  ('" CTRLD_ICM20608_FREQ_OBJECT_NAME "', '" CTRLD_ACTION_SET_FREQUENCY "', 100),"
                "  ('" CTRLD_BACKLIGHT_OBJECT_NAME "', '" CTRLD_ACTION_SET_VALUE "', 50),"
                "  ('" CTRLD_LIGHTSTRIP_OBJECT_NAME "', '" CTRLD_ACTION_SET_VALUE "', unicode('0')),"
                "  ('" CTRLD_MQ2_OBJECT_NAME "', '" CTRLD_ACTION_SET_THRESHOLD "', 50),"
                "  ('" CTRLD_BEEP_OBJECT_NAME "', '" CTRLD_ACTION_SET_INTERVAL_MS "', 500),"
                "  ('" CTRLD_BEEP_OBJECT_NAME "', '" CTRLD_ACTION_SET_TIMES "', 3)"
        }
    };
    
    const size_t n = ARRAYSIZE(tables);

    if (exec_sql(db, "BEGIN TRANSACTION;") != 0) {
        sqlite3_close(db);
        return -1;
    }

    for (size_t i = 0; i < n; i++) {
        if (exec_sql(db, tables[i].create_sql) != 0) {
            exec_sql(db, "ROLLBACK;");
            sqlite3_close(db);
            return -2;
        }

        if (tables[i].init_sql != NULL) {
            if (exec_sql(db, tables[i].init_sql) != 0) {
                exec_sql(db, "ROLLBACK;");
                sqlite3_close(db);
                return -3;
            }
        }
    }

    if (exec_sql(db, "COMMIT;") != 0) {
        exec_sql(db, "ROLLBACK;");
        sqlite3_close(db);
        return -4;
    }
}

/**
 * 使用预编译语句批量插入数据
 * 在 SQLite 中，如果每次 INSERT 都隐式开启并提交一个独立事务，
 * 每次提交都可能触发磁盘同步，批量写入会非常慢。
 * 用 BEGIN TRANSACTION ... COMMIT 包裹循环，速度通常会快几个数量级。
 */
int DB_Insert_SensorData(sqlite3 *db, SensorDataLocal_t * sensor_data, int has_sent) {
    const char *sql;
    sqlite3_stmt *stmt = NULL;
    char str[64];
    time_t rawtime;
    struct tm *timeinfo;

    time(&rawtime);
    timeinfo = localtime(&rawtime);

    sql = "INSERT INTO " SQLITE_SENSOR_LOG_TABLE_NAME " (ts, humidity, temperature, intensity, intensity_ir, proximity, "
            "mq2_percent, blocked, accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z, icm_temp, mq2_overrun, has_sent) "
            "VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8, ?9, ?10, ?11, ?12, ?13, ?14, ?15, ?16, ?17);";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "prepare 失败: %s\n", sqlite3_errmsg(db));
        return -1;
    }


    snprintf(str, sizeof(str), "%d-%d-%d %02d:%02d:%02d", timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                            timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                            timeinfo->tm_mday,        // 日
                                                            timeinfo->tm_hour,        // 时
                                                            timeinfo->tm_min,         // 分
                                                            timeinfo->tm_sec);        // 秒
    
    sqlite3_bind_text(stmt, 1, str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(stmt, 2, sensor_data->humidity);
    sqlite3_bind_double(stmt, 3, sensor_data->temperature);
    sqlite3_bind_double(stmt, 4, sensor_data->intensity_clear);
    sqlite3_bind_int(stmt, 5, sensor_data->intensity_ir);
    sqlite3_bind_int(stmt, 6, sensor_data->proximity);
    sqlite3_bind_int(stmt, 7, sensor_data->mq2_percent);
    sqlite3_bind_int(stmt, 8, sensor_data->blocked);
    sqlite3_bind_double(stmt, 9, sensor_data->accel_x);
    sqlite3_bind_double(stmt, 10, sensor_data->accel_y);
    sqlite3_bind_double(stmt, 11, sensor_data->accel_z);
    sqlite3_bind_double(stmt, 12, sensor_data->gyro_x);
    sqlite3_bind_double(stmt, 13, sensor_data->gyro_y);
    sqlite3_bind_double(stmt, 14, sensor_data->gyro_z);
    sqlite3_bind_double(stmt, 15, sensor_data->icm_temp);
    sqlite3_bind_int(stmt, 16, sensor_data->mq2_overrun);
    sqlite3_bind_int(stmt, 17, has_sent);
    
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        /* 如果等待了 500ms 还是被占用，这里会拿到 SQLITE_BUSY */
        fprintf(stderr, "insert 失败 (rc=%d): %s\n", rc, sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -1;
    }

    sqlite3_finalize(stmt);
    return 0;
}

int DB_Insert_EventLog(sqlite3 *db, struct tm *timeinfo, char *level, char* process, char *content){
    const char *sql;
    sqlite3_stmt *stmt = NULL;
    char str[64];

    sql = "INSERT INTO " SQLITE_EVENT_LOG_TABLE_NAME " (ts, level, process, content) VALUES (?1, ?2, ?3, ?4);";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "prepare 失败: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    snprintf(str, sizeof(str), "%d-%d-%d %02d:%02d:%02d", timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                            timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                            timeinfo->tm_mday,        // 日
                                                            timeinfo->tm_hour,        // 时
                                                            timeinfo->tm_min,         // 分
                                                            timeinfo->tm_sec);        // 秒
    sqlite3_bind_text(stmt, 1, str, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, level, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, process, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, content, -1, SQLITE_TRANSIENT);

    
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        /* 如果等待了 500ms 还是被占用，这里会拿到 SQLITE_BUSY */
        fprintf(stderr, "insert 失败 (rc=%d): %s\n", rc, sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -1;
    }

    sqlite3_finalize(stmt);
    return 0;
}

/**
 * 更新 device_status 表中指定 (object, action) 的 param 值
 *
 * @param db      已打开的 SQLite 数据库连接
 * @param object  对象名（如 CTRLD_BACKLIGHT_OBJECT_NAME）
 * @param action  动作名（如 CTRLD_ACTION_SET_VALUE）
 * @param param   新的整数参数值
 * @return        0 表示更新成功（且至少匹配到 1 行），
 *                1 表示未找到匹配的 (object, action) 记录，
 *               -1 表示执行出错
 */
int DB_UpdateStatus(sqlite3 *db, const char *object, const char *action, int param) {
    const char *sql =
        "UPDATE " SQLITE_DEVICE_STATUS_TABLE_NAME " "
        "SET param = ?1 "
        "WHERE object = ?2 AND action = ?3;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[" SQLITE_DEVICE_STATUS_TABLE_NAME "] prepare error: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    /* 绑定参数：?1 为新 param，?2 为 object，?3 为 action */
    sqlite3_bind_int(stmt, 1, param);
    sqlite3_bind_text(stmt, 2, object, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, action, -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "[" SQLITE_DEVICE_STATUS_TABLE_NAME "] update failed (obj=%s, act=%s): %s\n", object ? object : "(null)", action ? action : "(null)", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -2;
    }

    /* 检查本次 UPDATE 实际命中了多少行：
     * 因为主键是 (object, action)，正常情况下要么是 1（已更新），要么是 0（记录不存在） */
    int changed = sqlite3_changes(db);
    sqlite3_finalize(stmt);

    if (changed == 0) {
        fprintf(stderr, "[" SQLITE_DEVICE_STATUS_TABLE_NAME "] no match (obj=%s, act=%s)\n", object ? object : "(null)", action ? action : "(null)");
        return -3;
    }

    return 0;
}


/**
 * 使用预编译语句进行带条件查询
 */
int DB_GetSensorStatus(sqlite3 *db, const char *object_name, const char *action_name, int *param, bool *valid)
{
    const char *query_sql =
        "SELECT param "
        "FROM " SQLITE_DEVICE_STATUS_TABLE_NAME " "
        "WHERE object = ?1 AND action = ?2 "
        "LIMIT 1;";

    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(db, query_sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "sqlite3_prepare failed %s\n", sqlite3_errmsg(db));
        return -1;
    }

    /* 绑定查询条件 */
    sqlite3_bind_text(stmt, 1, object_name, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, action_name, -1, SQLITE_TRANSIENT);

    *valid = false;

    /* 每次调用 sqlite3_step(stmt)：
     * - 返回 SQLITE_ROW：表示查到一行数据，可通过 sqlite3_column_* 读取各列；
     * - 返回 SQLITE_DONE：表示结果集已遍历完毕；
     * - 返回其他值：表示查询过程中发生错误。 */
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        /* 列索引从 0 开始，对应 SELECT 列表的顺序 */
        *param = sqlite3_column_int(stmt, 0);
        *valid = true;
    }

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "sqlite3_step query failed %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return -2;
    }

    sqlite3_finalize(stmt);
    return 0;
}

int DB_DeInit(sqlite3 *db) {
    /* 关闭数据库连接：
     * 注意：必须先确保所有 sqlite3_stmt 都已经 sqlite3_finalize()，
     * 否则 sqlite3_close() 会返回 SQLITE_BUSY 且不会释放连接资源。 */
    int rc = sqlite3_close(db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "data base close error: %s\n", sqlite3_errmsg(db));
        return -EXIT_FAILURE;
    }

    return 0;
}


static HubLogger_t g_hublogger;

char *HubLog_Level_Str[] = {
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR"
};
int HubLog_Init(char *pid_name){
    g_hublogger.pid = getpid();
    g_hublogger.name = strdup(pid_name);

    return 0;
}

int HubLog(HubLog_Level_t level, char *content, bool to_db, sqlite3 *db){
    time_t rawtime;
    struct tm *timeinfo;
    char str[128];
    int ret;

    if(!g_hublogger.name){
        printf("No hublogger found for pid %d", getpid());
        return -1;
    }

    time(&rawtime);
    timeinfo = localtime(&rawtime);

    if(to_db && db){
        ret = DB_Insert_EventLog(db, timeinfo, HubLog_Level_Str[level], g_hublogger.name, content);
        if(ret < 0)
            HubLog(HUB_LOG_WARN, "DB insert failed", false, NULL);
        
        return ret;
    }
    else
        printf("[%s][%s][%d-%d-%d %02d:%02d:%02d] %s\r\n", HubLog_Level_Str[level], g_hublogger.name,
                                                            timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                            timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                            timeinfo->tm_mday,        // 日
                                                            timeinfo->tm_hour,        // 时
                                                            timeinfo->tm_min,         // 分
                                                            timeinfo->tm_sec,        // 秒
                                                            content);
    
    return 0;
}

int HubLog_DeInit(void){
    free(g_hublogger.name);

    return 0;
}