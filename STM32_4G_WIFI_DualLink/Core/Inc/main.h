/* main.h */
#ifndef MAIN_H_
#define MAIN_H_

#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

// =================== 用户配置 ===================
#define SERVER_IP       "8.153.18.127"
#define SERVER_PORT     10001
#define APN             "cmiot"
#define DEVICE_PW       "123456"
#define FIRMWARE_VER    "v1"

#define FLASH_SECTOR    FLASH_SECTOR_7      // 地址 0x08030000
#define EEPROM_ADDR     0x08030000          // Sector 7 起始地址

// Wi-Fi 配置结构体
typedef struct {
    uint8_t valid;
    char ssid[32];
    char password[64];
} WifiConfig_t;

extern WifiConfig_t wifiConfig;

// 连接类型
typedef enum {
    USE_4G,
    USE_WIFI
} ConnType_t;

// 全局状态
extern volatile uint8_t can_4G;
extern volatile uint8_t can_WIFI;

// 函数声明
void sendTCPData(const char* data);
void onServerMessage(const char* msg, ConnType_t from);
void sendStatusReport(void);
void configWIFI(const char* msg);
void powerOnESP(void);
void powerOnML307(void);
void sendOnlineNotification(ConnType_t conn);
int _write(int fd, char *ptr, int len);  // printf 重定向

#endif /* MAIN_H_ */
