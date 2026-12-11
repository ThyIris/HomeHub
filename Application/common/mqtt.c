#include "mqtt.h"

int MQTT_Publish(MQTTClient client, char *topic, char *payload) {
    int ret = 0;
    
    MQTTClient_message message = MQTTClient_message_initializer;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = MQTT_QOS;
    message.retained = 0;
    MQTTClient_deliveryToken token;
    ret = MQTTClient_publishMessage(client, topic, &message, &token);
    if(ret != MQTTCLIENT_SUCCESS)
        return ret;
    ret = MQTTClient_waitForCompletion(client, token, MQTT_TIMEOUT);
    if(ret != MQTTCLIENT_SUCCESS)
        return ret;
    
    return ret;
}

int MQTTClient_Connect(MQTTClient *client, MQTTClient_connectionLost* on_connectlost, MQTTClient_messageArrived* on_message, void* context){
    int ret = 0;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;

    ret = MQTTClient_create(client, MQTT_ADDRESS, MQTT_CLIENTID, 0, NULL);
    if(ret < 0)
        return ret;

    conn_opts.username = MQTT_USERNAME;
    conn_opts.password = MQTT_PASSWORD;
    conn_opts.keepAliveInterval = MQTT_KEEPALIVE_INTERVAL;

#if MQTT_USE_SSL
    MQTTClient_SSLOptions ssl_opts = MQTTClient_SSLOptions_initializer;
    ssl_opts.enableServerCertAuth = 1;
    conn_opts.ssl = &ssl_opts;
#endif

#if WILL_ON
    MQTTClient_willOptions will_opts = MQTTClient_willOptions_initializer;
    will_opts.topicName = MQTT_STATUS_TOPIC;
    will_opts.message = WILL_PAYLOAD;
    will_opts.qos = MQTT_QOS;
    will_opts.retained = 1;
    conn_opts.will = &will_opts;
#endif

    MQTTClient_setCallbacks(*client, context, on_connectlost, on_message, NULL);
    if ((ret = MQTTClient_connect(*client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("MQTT Client connect failed, return code %d\n", ret);
        return ret; 
    }

    MQTTClient_message message = MQTTClient_message_initializer;
    message.payload = ONLINE_PAYLOAD;
    message.payloadlen = strlen(ONLINE_PAYLOAD);
    message.qos = MQTT_QOS;
    message.retained = 1;
    MQTTClient_deliveryToken token;
    ret = MQTTClient_publishMessage(*client, MQTT_STATUS_TOPIC, &message, &token);
    if(ret != MQTTCLIENT_SUCCESS)
        return ret;
    ret = MQTTClient_waitForCompletion(*client, token, MQTT_TIMEOUT);
    if(ret != MQTTCLIENT_SUCCESS)
        return ret;

    return 0;
}

void MQTTClient_DisConnect(MQTTClient *client){
    MQTTClient_disconnect(*client, MQTT_DISCONNECT_TIMEOUT);
    MQTTClient_destroy(client);
}

// static _Atomic bool g_mqtt_connected = false;

// /* 连接成功 / 自动重连成功回调 */
// static void OnConnected(void *context, char *cause) {
//     MQTTAsync client = (MQTTAsync)context;

//     atomic_store(&g_mqtt_connected, true);
//     MQTTAsync_responseOptions sub_opts = MQTTAsync_responseOptions_initializer;
//     MQTTAsync_subscribe(client, MQTT_CMD_TOPIC, MQTT_QOS, &sub_opts);
//     MQTTAsync_PublishWithCtx(client, MQTT_STATUS_TOPIC, ONLINE_PAYLOAD, NULL, NULL, NULL);
// }

// /* 连接丢失回调（开启 automaticReconnect 时，内部会自动重连，这里主要更新状态） */
// static void OnConnectionLost(void *context, char *cause) {
//     atomic_store(&g_mqtt_connected, false);
//     printf("[MQTT] Connection lost: %s\n", cause ? cause : "unknown");
// }

// /* 消息到达回调（签名和 MQTTClient_messageArrived 略有不同：返回 int，1 表示已消费） */
// static int OnMessageArrived(void *context, char *topicName, int topicLen, MQTTAsync_message *message) {
//     (void)context;
//     (void)topicLen;
//     char *payload = (char *)message->payload;
//     printf("Received `%.*s` from `%s` topic\n", message->payloadlen, payload, topicName);

//     MQTTAsync_freeMessage(&message);
//     MQTTAsync_free(topicName);
//     return 1;
// }

// int MQTTAsync_PublishWithCtx(MQTTAsync client, const char *topic, const char *payload, MQTTAsync_onSuccess *onSuccess, MQTTAsync_onFailure *onFailure, void *context) {
//     MQTTAsync_message message = MQTTAsync_message_initializer;
//     MQTTAsync_responseOptions opts = MQTTAsync_responseOptions_initializer;

//     if (!atomic_load(&g_mqtt_connected)) {
//     return -1;
//     }

//     message.payload = (void *)payload;
//     message.payloadlen = (int)strlen(payload);
//     message.qos = MQTT_QOS;
//     message.retained = 0;

//     opts.onSuccess = onSuccess;
//     opts.onFailure = onFailure;
//     opts.context = context;

//     int rc = MQTTAsync_sendMessage(client, topic, &message, &opts);
//     if (rc != MQTTASYNC_SUCCESS) {
//         return -1;
//     }

//     return 0;
// }

// int MQTTAsync_Connect(MQTTAsync *client, MQTTAsync_connectionLost *on_connectlost, MQTTAsync_connected* on_connect, MQTTAsync_messageArrived* on_message, void* context) {
//     int ret = 0;
//     MQTTAsync_connectOptions conn_opts = MQTTAsync_connectOptions_initializer;
//     MQTTAsync_SSLOptions ssl_opts = MQTTAsync_SSLOptions_initializer;
//     MQTTAsync_willOptions will_opts = MQTTAsync_willOptions_initializer;

//     ret = MQTTAsync_create(client, MQTT_ADDRESS, MQTT_CLIENTID, MQTTCLIENT_PERSISTENCE_DEFAULT, NULL);
//     if (ret != MQTTASYNC_SUCCESS) {
//         printf("MQTTAsync_create failed, ret=%d\n", ret);
//         return ret;
//     }

//     ret = MQTTAsync_setCallbacks(*client, context, on_connectlost, on_message, NULL);
//     if (ret != MQTTASYNC_SUCCESS) {
//         printf("MQTTAsync_setCallbacks failed, ret=%d\n", ret);
//         return ret;
//     }

//     /* 注册重连成功回调，断线自动恢复后能重新订阅和补传 */
//     MQTTAsync_setConnected(*client, *client, on_connect);

//     conn_opts.keepAliveInterval = MQTT_KEEPALIVE_INTERVAL;
//     conn_opts.cleansession = 1;
//     conn_opts.automaticReconnect = 1;
//     conn_opts.minRetryInterval = 1;    // 最短重连间隔（秒）
//     conn_opts.maxRetryInterval = 10;   // 最长重连间隔（秒）
//     conn_opts.username = MQTT_USERNAME;
//     conn_opts.password = MQTT_PASSWORD;
//     conn_opts.onSuccess = NULL;
//     conn_opts.onFailure = NULL;

// #if MQTT_USE_SSL
//     ssl_opts.enableServerCertAuth = 1;
//     conn_opts.ssl = &ssl_opts;
// #endif

// #if WILL_ON
//     will_opts.topicName = MQTT_STATUS_TOPIC;
//     will_opts.message = WILL_PAYLOAD;
//     will_opts.qos = MQTT_QOS;
//     will_opts.retained = 1;
//     conn_opts.will = &will_opts;
// #endif

//     ret = MQTTAsync_connect(*client, &conn_opts);
//     if (ret != MQTTASYNC_SUCCESS) {
//         printf("MQTTAsync_connect failed, ret=%d\n", ret);
//         return ret;
//     }

//     return MQTTASYNC_SUCCESS;
// }

// void MQTTAsync_Connect(MQTTAsync *client){
//     MQTTAsync_disconnectOptions disc_opts = MQTTAsync_disconnectOptions_initializer;
//     disc_opts.timeout = MQTT_DISCONNECT_TIMEOUT;
//     MQTTAsync_disconnect(*client, &disc_opts);
//     MQTTAsync_destroy(client);
// }