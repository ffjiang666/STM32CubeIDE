#ifndef AT_COMMAND_H
#define AT_COMMAND_H

#include "main.h"

HAL_StatusTypeDef at_send_wait(UART_HandleTypeDef* huart, const char* cmd,
                               const char* expect, uint32_t timeout_ms);
uint8_t ml307Connect(void);
uint8_t espConnectWiFi(void);
uint8_t espConnectTCP(void);
void sendTCPData(const char* data);
void sendOnlineNotification(ConnType_t conn);
void sendStatusReport(void);
void configWIFI(const char* msg);
void onServerMessage(const char* msg, ConnType_t from);
void powerOnESP(void);
void powerOnML307(void);
char* getParamValue(const char* data, const char* param);

#endif
