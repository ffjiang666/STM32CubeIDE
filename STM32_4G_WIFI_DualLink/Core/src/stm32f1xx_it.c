/* stm32f1xx_it.c */
#include "main.h"
#include "stm32f1xx_hal.h"
#include "FreeRTOS.h"
#include "task.h"

extern UART_HandleTypeDef huart2, huart3;
extern QueueHandle_t xQueue_4G_Rx, xQueue_WIFI_Rx;
extern uint8_t rx_buffer_4G[], rx_buffer_wifi[];

void USART2_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart2);
        HAL_UART_DMAStop(&huart2);
        uint32_t len = sizeof(rx_buffer_4G) - __HAL_DMA_GET_COUNTER(huart2.hdmarx);
        char* buf = pvPortMalloc(len + 1);
        if (buf) {
            memcpy(buf, rx_buffer_4G, len);
            buf[len] = 0;
            xQueueSendFromISR(xQueue_4G_Rx, &buf, NULL);
        }
        HAL_UART_Receive_DMA(&huart2, rx_buffer_4G, sizeof(rx_buffer_4G));
    }
    HAL_UART_IRQHandler(&huart2);
}

void USART3_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huart3, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huart3);
        HAL_UART_DMAStop(&huart3);
        uint32_t len = sizeof(rx_buffer_wifi) - __HAL_DMA_GET_COUNTER(huart3.hdmarx);
        char* buf = pvPortMalloc(len + 1);
        if (buf) {
            memcpy(buf, rx_buffer_wifi, len);
            buf[len] = 0;
            xQueueSendFromISR(xQueue_WIFI_Rx, &buf, NULL);
        }
        HAL_UART_Receive_DMA(&huart3, rx_buffer_wifi, sizeof(rx_buffer_wifi));
    }
    HAL_UART_IRQHandler(&huart3);
}

/* 弱函数定义，防止未定义错误 */
void SysTick_Handler(void)
{
    HAL_IncTick();
    #if (INCLUDE_xTaskGetSchedulerState == 1)
      if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
    #endif
    {
        xPortSysTickHandler();
    }
}

void PendSV_Handler(void)
{
    xPortPendSVHandler();
}

void SVC_Handler(void)
{
    vPortSVCHandler();
}
