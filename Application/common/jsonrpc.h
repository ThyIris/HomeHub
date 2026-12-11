#ifndef __JSONRPC_H
#define __JSONRPC_H 

#include "hub.h"

#ifdef __cplusplus
extern "C" {
#endif

int CJson_Packed(char *object, char *action, int param, bool is_ret, char *str, unsigned int len);
int CJson_Parse_Socket(char *object, char *action, int *param, bool *is_ret, unsigned int len, char *json_str);
int CJson_SocketSend(char *object, char *action, int param, bool is_ret, int socket_fd, char *target_socket_path);
int CJson_SensorPack(char *payload, unsigned int len, SensorDataLocal_t * sensor_data, const char *tim);

#ifdef __cplusplus
}
#endif

#endif