/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "cmsis_os.h"

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

// =================== 用户配置 ===================
#define SERVER_IP       "8.153.18.127"
#define SERVER_PORT     10001
#define APN             "cmiot"
#define DEVICE_PW       "123456"
#define FIRMWARE_VER    "v1"

#define EEPROM_PAGE     384                 // 对应地址 0x08030000
#define EEPROM_ADDR     0x08030000          // 扇区 7 起始地址（实际是第 384 页）

extern IWDG_HandleTypeDef hiwdg;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern DMA_HandleTypeDef hdma_usart3_rx;

extern TimerHandle_t xTimerHB;
extern TimerHandle_t xTimerSR;

extern volatile uint8_t can_4G;
extern volatile uint8_t can_WIFI;
typedef struct {
    uint8_t valid;
    char ssid[32];
    char password[64];
} WifiConfig_t;
extern WifiConfig_t wifiConfig;

// 全局缓冲区
extern uint8_t rx_buffer_4G[];
extern uint8_t rx_buffer_wifi[];


typedef enum {
    USE_4G,
    USE_WIFI
} ConnType_t;

// ====== 函数声明（确保编译器知道这些函数存在）======
#include "main.h"
#include "cmsis_os.h"        // 这个是 CubeMX 自动生成的封装层

void Task_4G_Handler(void *argument);
void Task_WiFi_Handler(void *argument);
void Task_MainControl(void *argument);

void Heartbeat_Callback(TimerHandle_t xTimer);
void StatusReport_Callback(TimerHandle_t xTimer);

void Heartbeat_Callback(TimerHandle_t xTimer);
void StatusReport_Callback(TimerHandle_t xTimer);

// 全局变量 extern 声明
extern volatile uint8_t can_4G;
extern volatile uint8_t can_WIFI;

// ====== 函数声明（关键！必须加）======
void readWifiConfig(WifiConfig_t* cfg);
HAL_StatusTypeDef saveWifiConfig(WifiConfig_t* cfg);

void powerOnESP(void);
void powerOnML307(void);

void sendTCPData(const char* data);
void sendStatusReport(void);
void configWIFI(const char* msg);
void onServerMessage(const char* msg, ConnType_t from);
void sendOnlineNotification(ConnType_t conn);

// 任务和回调函数
void Task_4G_Handler(void *argument);
void Task_WiFi_Handler(void *argument);
void Task_MainControl(void *argument);
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ML307_PWR_KEY_Pin GPIO_PIN_4
#define ML307_PWR_KEY_GPIO_Port GPIOA
#define ML307_RESET_Pin GPIO_PIN_5
#define ML307_RESET_GPIO_Port GPIOA
#define LED_PIN_Pin GPIO_PIN_6
#define LED_PIN_GPIO_Port GPIOA
#define ESP_GPIO0_Pin GPIO_PIN_12
#define ESP_GPIO0_GPIO_Port GPIOB
#define ESP_RST_Pin GPIO_PIN_13
#define ESP_RST_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
