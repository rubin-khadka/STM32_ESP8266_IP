/*
 * esp8266.h
 *
 *  Created on: Mar 7, 2026
 *      Author: Rubin Khadka
 */

#ifndef INC_ESP8266_H_
#define INC_ESP8266_H_

#include "main.h"
#include "stdint.h"

typedef enum {
    ESP_OK = 0,
    ESP_ERROR = 1,
    ESP_TIMEOUT = 2,
    ESP_NO_RESPONSE = 3,
    ESP_WIFI_FAIL = 4
} ESP_Status;

typedef enum {
    ESP_DISCONNECTED = 0,
    ESP_CONNECTING = 1,
    ESP_CONNECTED_NO_IP = 2,
    ESP_CONNECTED_IP = 3
} ESP_State;

// Public Functions
ESP_Status ESP8266_Init(UART_HandleTypeDef *uart);
ESP_Status ESP8266_ConnectWifi(const char *ssid, const char *password, char *ip_out, int ip_len);
ESP_Status ESP8266_SendCommand(const char *cmd, const char *expected, uint32_t timeout_ms);
ESP_State  ESP8266_GetState(void);
char*      ESP8266_GetLastResponse(void);
void       ESP8266_ClearBuffer(void);

#endif /* INC_ESP8266_H_ */
