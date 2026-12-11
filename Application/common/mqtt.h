#ifndef __MQTT_H
#define __MQTT_H

#include "hub.h"
#include "MQTTClient.h"
// #include "MQTTAsync.h"

#ifdef __cplusplus
extern "C" {
#endif

int MQTT_Publish(MQTTClient client, char *topic, char *payload);
int MQTTClient_Connect(MQTTClient *client, MQTTClient_connectionLost* on_connectlost, MQTTClient_messageArrived* on_message, void* context);
void MQTTClient_DisConnect(MQTTClient *client);

#ifdef __cplusplus
}
#endif

#endif