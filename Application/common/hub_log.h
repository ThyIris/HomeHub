#ifndef __HUB_LOG_H
#define __HUB_LOG_H 

#include "hub.h"
#include "sqlite3.h"

typedef struct {
    const char *name;       /* 表名，仅用于打印日志 */
    const char *create_sql; /* 必须带 IF NOT EXISTS */
    const char *init_sql;   /* 可选：初始化 SQL（建议用 INSERT OR IGNORE） */
} table_schema_t;

#ifdef __cplusplus
extern "C" {
#endif

int DB_Init(const char *db_path, sqlite3 **out_db);
int DB_CreatTables(sqlite3 *db);
int DB_Insert_SensorData(sqlite3 *db, SensorDataLocal_t * sensor_data, int has_sent);
int DB_Insert_EventLog(sqlite3 *db, struct tm *timeinfo, char *level, char* process, char *content);
int DB_UpdateStatus(sqlite3 *db, const char *object, const char *action, int param);
int DB_GetSensorStatus(sqlite3 *db, const char *object_name, const char *action_name, int *param, bool *valid);
int DB_DeInit(sqlite3 *db);
int HubLog_Init(char *pid_name);
int HubLog(HubLog_Level_t level, char *content, bool to_db, sqlite3 *db);
int HubLog_DeInit(void);

#ifdef __cplusplus
}
#endif

#endif