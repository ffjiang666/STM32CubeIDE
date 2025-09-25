/* main.c */
#include "main.h"
#include <stdio.h>
#include <string.h>

// 外设句柄
UART_HandleTypeDef huart1;  // 调试串口
UART_HandleTypeDef huart2;  // 4G - ML307S
UART_HandleTypeDef huart3;  // WiFi - ESP-01S
IWDG_HandleTypeDef hiwdg;   // 看门狗

// 队列
QueueHandle_t xQueue_4G_Rx;
QueueHandle_t xQueue_WIFI_Rx;

// 缓冲区
uint8_t rx_buffer_4G[2048];
uint8_t rx_buffer_wifi[2048];

// 全局变量
volatile uint8_t can_4G = 0;
volatile uint8_t can_WIFI = 0;
WifiConfig_t wifiConfig = {0};

// 任务函数声明
void Task_4G_Handler(void *argument);
void Task_WiFi_Handler(void *argument);
void Task_MainControl(void *argument);

// 定时器回调
void Heartbeat_Callback(TimerHandle_t xTimer);
void StatusReport_Callback(TimerHandle_t xTimer);

// 重定向 printf
int _write(int fd, char *ptr, int len) {
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);
    return len;
}
void Error_Handler(void)
{
    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        HAL_Delay(100);
    }
}

int main(void)
{
    // -------- 初始化系统 --------
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();   // 调试串口
    MX_USART2_UART_Init();   // ML307S (4G)
    MX_USART3_UART_Init();   // ESP-01S (Wi-Fi)
    MX_IWDG_Init();          // 看门狗

    // -------- 外设初始化 --------
    // 初始化 LED
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_RESET);

    // 加载 Wi-Fi 配置
    readWifiConfig(&wifiConfig);

    // 上电模块
    powerOnESP();
    powerOnML307();
    HAL_Delay(5000);  // 等待模块启动

    // -------- 启动串口 DMA + IDLE 接收 --------
    // 注意顺序：先启动 DMA，再使能 IDLE 中断
    HAL_UART_Receive_DMA(&huart2, rx_buffer_4G, sizeof(rx_buffer_4G));
    HAL_UART_Receive_DMA(&huart3, rx_buffer_wifi, sizeof(rx_buffer_wifi));

    __HAL_UART_ENABLE_IT(&huart2, UART_IT_IDLE);
    __HAL_UART_ENABLE_IT(&huart3, UART_IT_IDLE);

    // -------- 设置中断优先级 --------
    // 优先级说明：
    // 数字越小，优先级越高
    NVIC_SetPriority(USART2_IRQn, 3);              // USART2 接收中断
    NVIC_SetPriority(DMA1_Channel6_IRQn, 2);       // DMA1_Channel6 (USART2_RX)
    
    NVIC_SetPriority(USART3_IRQn, 3);              // USART3 接收中断
    NVIC_SetPriority(DMA1_Channel3_IRQn, 2);       // DMA1_Channel3 (USART3_RX)

    // -------- 创建 FreeRTOS 队列 --------
    xQueue_4G_Rx = xQueueCreate(10, sizeof(char*));
    xQueue_WIFI_Rx = xQueueCreate(10, sizeof(char*));

    if (xQueue_4G_Rx == NULL || xQueue_WIFI_Rx == NULL) {
        Error_Handler();  // 队列创建失败
    }

    // -------- 创建任务 --------
    if (xTaskCreate(Task_4G_Handler, "4G", 512, NULL, 3, NULL) != pdPASS) {
        Error_Handler();
    }
    if (xTaskCreate(Task_WiFi_Handler, "WiFi", 512, NULL, 3, NULL) != pdPASS) {
        Error_Handler();
    }
    if (xTaskCreate(Task_MainControl, "Main", 256, NULL, 2, NULL) != pdPASS) {
        Error_Handler();
    }

    // -------- 创建并启动定时器 --------
    TimerHandle_t xTimerHB = xTimerCreate("HB", pdMS_TO_TICKS(60000), pdTRUE, 0, Heartbeat_Callback);
    TimerHandle_t xTimerSR = xTimerCreate("Report", pdMS_TO_TICKS(120000), pdTRUE, 0, StatusReport_Callback);

    if (xTimerHB == NULL || xTimerSR == NULL) {
        Error_Handler();  // 定时器创建失败
    }

    if (xTimerStart(xTimerHB, 0) != pdPASS || xTimerStart(xTimerSR, 0) != pdPASS) {
        Error_Handler();
    }

    // -------- 启动调度器前喂一次狗 --------
    HAL_IWDG_Refresh(&hiwdg);

    // -------- 启动 FreeRTOS 调度器 --------
    vTaskStartScheduler();

    // 如果到达这里，说明调度器启动失败
    while (1) {
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
        HAL_Delay(200);
    }
}

void Task_4G_Handler(void *argument)
{
    char* rx_data;
    ml307Connect();

    for (;;) {
        if (xQueueReceive(xQueue_4G_Rx, &rx_data, portMAX_DELAY) == pdPASS) {
            if (strstr(rx_data, "+IPD,")) {
                char* payload = strstr(rx_data, ":");
                if (payload) onServerMessage(payload + 1, USE_4G);
            } else if (strstr(rx_data, "CLOSED") || strstr(rx_data, "ERROR")) {
                can_4G = 0;
            }
            vPortFree(rx_data);
        }
        HAL_IWDG_Refresh(&hiwdg);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void Task_WiFi_Handler(void *argument)
{
    char* rx_data;
    if (wifiConfig.valid == 0xAA) espConnectTCP();

    for (;;) {
        if (xQueueReceive(xQueue_WIFI_Rx, &rx_data, portMAX_DELAY) == pdPASS) {
            if (strstr(rx_data, "+IPD,")) {
                char* payload = strstr(rx_data, ":");
                if (payload) onServerMessage(payload + 1, USE_WIFI);
            } else if (strstr(rx_data, "CLOSED")) {
                can_WIFI = 0;
            }
            vPortFree(rx_data);
        }
        HAL_IWDG_Refresh(&hiwdg);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void Task_MainControl(void *argument)
{
    TickType_t lastWake = xTaskGetTickCount();
    uint32_t led_timer = 0;
    uint8_t led_state = 0;

    for (;;) {
        // 1Hz LED 指示灯
        if ((xTaskGetTickCount() - led_timer) >= 1000) {
            led_state = !led_state;
            HAL_GPIO_WritePin(LED_PORT, LED_PIN, led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
            led_timer = xTaskGetTickCount();
        }

        // 双链路自动重连
        if (!can_4G && !can_WIFI) {
            if (ml307Connect()) can_4G = 1;
            else if (wifiConfig.valid == 0xAA && espConnectTCP()) can_WIFI = 1;
        }

        HAL_IWDG_Refresh(&hiwdg);
        vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(1000));
    }
}

void Heartbeat_Callback(TimerHandle_t xTimer)
{
    sendTCPData(" ");
}

void StatusReport_Callback(TimerHandle_t xTimer)
{
    sendStatusReport();
}
