#include "jsonrpc.h"
#include "cJSON.h"
int CJson_Packed(char *object, char *action, int param, bool is_ret, char *str, unsigned int len){
    char *json_str;
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("cJSON_Create failed\r\n");
        return -1;
    }

    cJSON_AddStringToObject(root, CJSON_KEY_OBJECT_NAME, object);
    cJSON_AddStringToObject(root, CJSON_KEY_ACTION_NAME, action);
    cJSON_AddNumberToObject(root, CJSON_KEY_PARAM_NAME, param);
    is_ret ? cJSON_AddTrueToObject(root, CJSON_KEY_ISRET_NAME) : cJSON_AddFalseToObject(root, CJSON_KEY_ISRET_NAME);
    json_str = cJSON_Print(root);

    strncpy(str, json_str, len);
    str[len < strlen(json_str) ? (len-1) : strlen(json_str)] = '\0';

    free(json_str);
    cJSON_Delete(root);

    return 0;
}

int CJson_Parse_Socket(char *object, char *action, int *param, bool *is_ret, unsigned int len, char *json_str){
    cJSON *item;
    cJSON *parsed = cJSON_Parse(json_str);
    if (parsed == NULL) {
        printf("cJSON_Parse failed\r\n");
        return -1;
    }

    item = cJSON_GetObjectItemCaseSensitive(parsed, CJSON_KEY_OBJECT_NAME);
    if (cJSON_IsString(item)) {
        strncpy(object, item->valuestring, len);
        object[len < strlen(item->valuestring) ? (len-1) : strlen(item->valuestring)] = '\0';
    } else {
        printf("Incorrect cJson\r\n");
        return -1;
    }

    item = cJSON_GetObjectItemCaseSensitive(parsed, CJSON_KEY_ACTION_NAME);
    if (cJSON_IsString(item)) {
        strncpy(action, item->valuestring, len);
        action[len < strlen(item->valuestring) ? (len-1) : strlen(item->valuestring)] = '\0';
    } else {
        printf("Incorrect cJson\r\n");
        return -1;
    }

    item = cJSON_GetObjectItemCaseSensitive(parsed, CJSON_KEY_PARAM_NAME);
    if (cJSON_IsNumber(item)) {
        *param = item->valueint;
    } else {
        printf("Incorrect cJson\r\n");
        return -1;
    }

    item = cJSON_GetObjectItemCaseSensitive(parsed, CJSON_KEY_ISRET_NAME);
    if (cJSON_IsBool(item)) {
        cJSON_IsTrue(item) ? (*is_ret = true) : (*is_ret = false);
    } else {
        printf("Incorrect cJson\r\n");
        return -1;
    }

    cJSON_Delete(parsed);

    return 0;
}

int CJson_SocketSend(char *object, char *action, int param, bool is_ret, int socket_fd, char *target_socket_path){
    int ret;
    char cjson_str[CJSON_BUF_LEN] = {0};
    struct sockaddr_un socket_addr = {0};

    ret = CJson_Packed(object, action, param, is_ret, cjson_str, sizeof(cjson_str));
    if(ret < 0){
        printf("CJson_Packed failed\r\n");
        return ret;
    }

    socket_addr.sun_family = AF_UNIX;
    strncpy(socket_addr.sun_path, target_socket_path, sizeof(socket_addr.sun_path)-1);
    ret = sendto(socket_fd, cjson_str, strlen(cjson_str)+1, 0, (struct sockaddr *)&socket_addr, sizeof(socket_addr));
    if(ret < 0){
        printf("fail to send to %s\r\n", socket_addr.sun_path);
        perror("sendto error");
        return ret;
    }

    return 0;
}

int CJson_SensorPack(char *payload, unsigned int len, SensorDataLocal_t * sensor_data, const char *tim){
    char str[64] = {0};
    char *json_str;
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        printf("cJSON_Create failed\r\n");
        return -1;
    }

    time_t rawtime;
    struct tm *timeinfo;

    if(tim == NULL){
        time(&rawtime);
        timeinfo = localtime(&rawtime);
    
        snprintf(str, sizeof(str), "%d-%d-%d %02d:%02d:%02d", timeinfo->tm_year + 1900, // 年份需要加上 1900
                                                                timeinfo->tm_mon + 1,     // 月份是 0-11，需要加 1
                                                                timeinfo->tm_mday,        // 日
                                                                timeinfo->tm_hour,        // 时
                                                                timeinfo->tm_min,         // 分
                                                                timeinfo->tm_sec);        // 秒
        cJSON_AddStringToObject(root, "time", str);
    }
    else
        cJSON_AddStringToObject(root, "time", tim);

    cJSON_AddNumberToObject(root, "humidity", sensor_data->humidity);
    cJSON_AddNumberToObject(root, "temperature", sensor_data->temperature);
    cJSON_AddNumberToObject(root, "intensity", sensor_data->intensity_clear);
    cJSON_AddNumberToObject(root, "intensity_ir", sensor_data->intensity_ir);
    cJSON_AddNumberToObject(root, "proximity", sensor_data->proximity);
    cJSON_AddNumberToObject(root, "mq2_percent", sensor_data->mq2_percent);
    cJSON_AddBoolToObject(root, "mq2_overrun", sensor_data->mq2_overrun);
    cJSON_AddNumberToObject(root, "blocked", sensor_data->blocked);
    cJSON_AddNumberToObject(root, "accel_x", sensor_data->accel_x);
    cJSON_AddNumberToObject(root, "accel_y", sensor_data->accel_y);
    cJSON_AddNumberToObject(root, "accel_z", sensor_data->accel_z);
    cJSON_AddNumberToObject(root, "gyro_x", sensor_data->gyro_x);
    cJSON_AddNumberToObject(root, "gyro_y", sensor_data->gyro_y);
    cJSON_AddNumberToObject(root, "gyro_z", sensor_data->gyro_z);
    cJSON_AddNumberToObject(root, "icm_temp", sensor_data->icm_temp);

    json_str = cJSON_Print(root);

    strncpy(payload, json_str, len);
    payload[len < strlen(json_str) ? (len-1) : strlen(json_str)] = '\0';

    free(json_str);
    cJSON_Delete(root);

    return 0;
}