#include "at_command.h"
#include "flash_eeprom.h"
#include <stdio.h>
#include <string.h>

extern UART_HandleTypeDef huart2, huart3;
extern volatile uint8_t can_4G, can_WIFI;
extern WifiConfig_t wifiConfig;

static char device_uid[16] = "UNKNOWN";

// 发送 AT 指令并等待响应
HAL_StatusTypeDef at_send_wait(UART_HandleTypeDef* huart, const char* cmd,
                               const char* expect, uint32_t timeout_ms)
{
    HAL_UART_Transmit(huart, (uint8_t*)cmd, strlen(cmd), 1000);
    HAL_UART_Transmit(huart, (uint8_t*)"\r\n", 2, 100);

    uint32_t start = HAL_GetTick();
    char rx[128] = {0};
    uint32_t idx = 0;

    while (HAL_GetTick() - start < timeout_ms) {
        if (huart->RxXferSize - __HAL_DMA_GET_COUNTER(huart->hdmarx) > idx) {
            char c = ((uint8_t*)huart->pRxBuffPtr)[idx++];
            if (idx < 127) rx[idx] = c;
            if (strstr(rx, expect)) return HAL_OK;
            if (strlen(rx) >= 127) memmove(rx, rx+1, 127); // 滑动窗口
        }
        vTaskDelay(10);
    }
    return HAL_TIMEOUT;
}

// 获取 IMEI
void getIMEI(void)
{
    at_send_wait(&huart2, "AT+CGSN=1", "+CGSN:", 5000);
    // 实际项目中可解析返回值存入 device_uid
    strcpy(device_uid, "STM32F103");
}

// 4G 模块上电
void powerOnML307(void)
{
    HAL_GPIO_WritePin(ML307_PWR_KEY_PORT, ML307_PWR_KEY, GPIO_PIN_SET);
    HAL_Delay(100);
    HAL_GPIO_WritePin(ML307_PWR_KEY_PORT, ML307_PWR_KEY, GPIO_PIN_RESET);
    HAL_Delay(2000);
    HAL_GPIO_WritePin(ML307_PWR_KEY_PORT, ML307_PWR_KEY, GPIO_PIN_SET);
    HAL_Delay(5000);
}

// ESP-01S 上电
void powerOnESP(void)
{
    HAL_GPIO_WritePin(ESP_RST_PIN_PORT, ESP_RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(ESP_RST_PIN_PORT, ESP_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(500);
}

// 解析参数
char* getParamValue(const char* data, const char* param)
{
    static char value[64];
    const char* start = strstr(data, param);
    if (!start) return NULL;
    start += strlen(param) + 1;
    char* end = strchr(start, '&');
    int len = end ? end - start : strlen(start);
    len = len > 63 ? 63 : len;
    strncpy(value, start, len);
    value[len] = '\0';
    return value;
}

// 4G 连接
uint8_t ml307Connect(void)
{
    if (at_send_wait(&huart2, "AT", "OK", 5000) != HAL_OK) return 0;
    if (at_send_wait(&huart2, "AT+CPIN?", "READY", 3000) != HAL_OK) return 0;
    if (at_send_wait(&huart2, "AT+CGATT=1", "OK", 15000) != HAL_OK) return 0;

    char apn_cmd[64];
    snprintf(apn_cmd, sizeof(apn_cmd), "AT+CGDCONT=1,\"IP\",\"%s\"", APN);
    at_send_wait(&huart2, apn_cmd, "OK", 15000);

    at_send_wait(&huart2, "AT+MIPCALL=1,0", "OK", 5000);
    if (at_send_wait(&huart2, "AT+MIPCALL=1,1", "+MIPCALL:", 10000) != HAL_OK) return 0;

    char tcp_cmd[128];
    snprintf(tcp_cmd, sizeof(tcp_cmd), "AT+MIPOPEN=0,\"TCP\",\"%s\",%d", SERVER_IP, SERVER_PORT);
    if (at_send_wait(&huart2, tcp_cmd, "+MIPOPEN: 0,0", 15000) != HAL_OK) return 0;

    can_4G = 1;
    sendOnlineNotification(USE_4G);
    return 1;
}

// ESP 连接 Wi-Fi
uint8_t espConnectWiFi(void)
{
    if (wifiConfig.valid != 0xAA || strlen(wifiConfig.ssid) == 0) return 0;

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CWJAP=\"%s\",\"%s\"", wifiConfig.ssid, wifiConfig.password);
    return at_send_wait(&huart3, cmd, "WIFI CONNECTED", 20000) == HAL_OK;
}

// ESP 建立 TCP
uint8_t espConnectTCP(void)
{
    at_send_wait(&huart3, "AT+CIPMUX=0", "OK", 1000);
    if (!espConnectWiFi()) return 0;

    char cmd[128];
    snprintf(cmd, sizeof(cmd), "AT+CIPSTART=\"TCP\",\"%s\",%d", SERVER_IP, SERVER_PORT);
    if (at_send_wait(&huart3, cmd, "CONNECT", 30000) == HAL_OK) {
        can_WIFI = 1;
        if (!can_4G) sendOnlineNotification(USE_WIFI);
        return 1;
    }
    return 0;
}

// 发送 TCP 数据
void sendTCPData(const char* data)
{
    if (can_4G) {
        char cmd[128];
        snprintf(cmd, sizeof(cmd), "AT+MIPSEND=0,%d,\"%s\"", strlen(data), data);
        if (at_send_wait(&huart2, cmd, "OK", 3000) != HAL_OK) can_4G = 0;
    } else if (can_WIFI) {
        char cmd[32];
        snprintf(cmd, sizeof(cmd), "AT+CIPSEND=%d", strlen(data));
        if (at_send_wait(&huart3, cmd, ">", 2000) == HAL_OK) {
            HAL_Delay(10);
            HAL_UART_Transmit(&huart3, (uint8_t*)data, strlen(data), 1000);
            at_send_wait(&huart3, "", "SEND OK", 5000);
        } else {
            can_WIFI = 0;
        }
    }
}

// 上线通知
void sendOnlineNotification(ConnType_t conn)
{
    char data[128];
    snprintf(data, sizeof(data), "uid=%s&pw=%s&event=online&sfver=%s",
             device_uid, DEVICE_PW, FIRMWARE_VER);
    sendTCPData(data);
}

// 状态上报
void sendStatusReport(void)
{
    char msg[128];
    snprintf(msg, sizeof(msg), "uid=%s&pw=%s&event=S&V=%d%d",
             device_uid, DEVICE_PW, can_4G, can_WIFI);
    sendTCPData(msg);
}

// 配置 Wi-Fi
void configWIFI(const char* msg)
{
    char* ssid = getParamValue(msg, "ssid");
    char* pwd = getParamValue(msg, "pwd");
    if (!ssid || !pwd) return;

    strcpy(wifiConfig.ssid, ssid);
    strcpy(wifiConfig.password, pwd);
    wifiConfig.valid = 0xAA;
    saveWifiConfig(&wifiConfig);

    char reply[128];
    snprintf(reply, sizeof(reply), "event=configWIFIOK&uid=%s&ssid=%s&pwd=%s", device_uid, ssid, pwd);
    sendTCPData(reply);

    if (espConnectTCP()) can_WIFI = 1;
}

// 服务器消息回调
void onServerMessage(const char* msg, ConnType_t from)
{
    if (strstr(msg, "op=run")) {
        // processRunCommand(msg);
    } else if (strstr(msg, "event=status") || strstr(msg, "op=report")) {
        sendStatusReport();
    } else if (strstr(msg, "event=configWIFI")) {
        configWIFI(msg);
    }
}
