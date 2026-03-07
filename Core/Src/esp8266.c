/*
 * esp8266.c
 *
 *  Created on: Mar 7, 2026
 *      Author: Rubin Khadka
 */

#include "esp8266.h"
#include <string.h>
#include <stdio.h>

#define ESP_RX_BUFFER_SIZE 2048

// Private Variables
static UART_HandleTypeDef *esp_uart = NULL;
static uint8_t rx_buffer[ESP_RX_BUFFER_SIZE];
static ESP_State current_state = ESP_DISCONNECTED;
static uint32_t last_activity = 0;

// Private Function Prototypes
static int Wait_Response(const char *expected, uint32_t timeout_ms);
static void Clear_Uart_Buffer(void);
static ESP_Status Parse_Ip_From_Response(char *ip_out, int ip_len);

// Initialize ESP8266 Module
ESP_Status ESP8266_Init(UART_HandleTypeDef *uart)
{
  ESP_Status res;

  // Store UART handle
  esp_uart = uart;
  current_state = ESP_DISCONNECTED;

  printf("[ESP] Initializing...\n");
  HAL_Delay(1000);  // Give module time to power up

  // Test communication
  printf("[ESP] Testing connection...\n");
  res = ESP8266_SendCommand("AT\r\n", "OK", 2000);
  if(res != ESP_OK)
  {
    printf("[ESP] No response from module!\n");
    return ESP_NO_RESPONSE;
  }
  printf("[ESP] Module responding!\n");

  // Disable echo (cleaner responses)
  res = ESP8266_SendCommand("ATE0\r\n", "OK", 1000);
  if(res != ESP_OK)
  {
    printf("[ESP] Failed to disable echo\n");
    return ESP_ERROR;
  }

  printf("[ESP] Initialization complete!\n");
  return ESP_OK;
}

// Connect to WiFi Network
ESP_Status ESP8266_ConnectWifi(const char *ssid, const char *password, char *ip_out, int ip_len)
{
  char command[256];
  ESP_Status res;

  printf("[ESP] Setting station mode...\n");
  res = ESP8266_SendCommand("AT+CWMODE=1\r\n", "OK", 2000);
  if(res != ESP_OK)
  {
    printf("[ESP] Failed to set mode\n");
    return ESP_ERROR;
  }

  printf("[ESP] Connecting to '%s'...\n", ssid);
  current_state = ESP_CONNECTING;

  // Build connection command
  snprintf(command, sizeof(command), "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);

  // Try to connect (this can take 10-15 seconds)
  res = ESP8266_SendCommand(command, "WIFI CONNECTED", 15000);
  if(res != ESP_OK)
  {
    printf("[ESP] WiFi connection failed\n");
    current_state = ESP_DISCONNECTED;
    return ESP_WIFI_FAIL;
  }

  printf("[ESP] Connected to WiFi, getting IP...\n");
  current_state = ESP_CONNECTED_NO_IP;

  // Wait a moment for IP assignment
  HAL_Delay(1000);

  // Get IP address
  res = ESP8266_SendCommand("AT+CIFSR\r\n", "STAIP", 3000);
  if(res == ESP_OK)
  {
    if(Parse_Ip_From_Response(ip_out, ip_len) == ESP_OK)
    {
      printf("[ESP] Got IP: %s\n", ip_out);
      current_state = ESP_CONNECTED_IP;
      return ESP_OK;
    }
  }

  printf("[ESP] Connected but no IP yet\n");
  return ESP_OK;  // Still connected, just no IP yet
}

// Send AT Command and Wait for Expected Response
ESP_Status ESP8266_SendCommand(const char *cmd, const char *expected, uint32_t timeout_ms)
{
  if(esp_uart == NULL)
  {
    return ESP_ERROR;
  }

  // Clear any old data
  Clear_Uart_Buffer();
  memset(rx_buffer, 0, sizeof(rx_buffer));

  // Send the command
  printf("[ESP] >> %s", cmd);  // Note: cmd already has \r\n

  if(HAL_UART_Transmit(esp_uart, (uint8_t*) cmd, strlen(cmd), 100) != HAL_OK)
  {
    return ESP_ERROR;
  }

  last_activity = HAL_GetTick();

  // Wait for expected response
  if(Wait_Response(expected, timeout_ms))
  {
    return ESP_OK;
  }

  return ESP_TIMEOUT;
}

// Wait for Expected String in Response
static int Wait_Response(const char *expected, uint32_t timeout_ms)
{
  uint32_t start = HAL_GetTick();
  uint16_t index = 0;
  uint8_t ch;

  while((HAL_GetTick() - start) < timeout_ms)
  {
    // Check if character available
    if(HAL_UART_Receive(esp_uart, &ch, 1, 10) == HAL_OK)
    {
      // Store character
      if(index < sizeof(rx_buffer) - 1)
      {
        rx_buffer[index++] = ch;
        rx_buffer[index] = '\0';
      }

      // Check for expected string
      if(strstr((char*) rx_buffer, expected) != NULL)
      {
        printf("[ESP] << Found '%s'\n", expected);
        printf("[ESP] Full: %s\n", rx_buffer);
        return 1;  // Found it!
      }

      // Check for common errors
      if(strstr((char*) rx_buffer, "ERROR") != NULL)
      {
        printf("[ESP] << Received ERROR\n");
        return 0;
      }

      if(strstr((char*) rx_buffer, "busy") != NULL)
      {
        printf("[ESP] Module busy, retrying...\n");
        HAL_Delay(1000);
        index = 0;  // Start fresh
        memset(rx_buffer, 0, sizeof(rx_buffer));
        continue;
      }
    }
  }

  printf("[ESP] << Timeout waiting for '%s'\n", expected);
  printf("[ESP] Buffer: %s\n", rx_buffer);
  return 0;  // Timeout
}

// Parse IP Address from CIFSR Response
static ESP_Status Parse_Ip_From_Response(char *ip_out, int ip_len)
{
  char *ip_start = strstr((char*) rx_buffer, "STAIP,\"");

  if(ip_start == NULL)
  {
    return ESP_ERROR;
  }

  ip_start += 7;  // Skip past "STAIP,""
  char *ip_end = strchr(ip_start, '"');

  if(ip_end == NULL)
  {
    return ESP_ERROR;
  }

  int len = ip_end - ip_start;
  if(len < ip_len)
  {
    strncpy(ip_out, ip_start, len);
    ip_out[len] = '\0';
    return ESP_OK;
  }

  return ESP_ERROR;
}

// Clear UART Buffer
static void Clear_Uart_Buffer(void)
{
  uint8_t dummy;
  while(HAL_UART_Receive(esp_uart, &dummy, 1, 10) == HAL_OK)
  {
    // Just discard
  }
}

// Get Current State
ESP_State ESP8266_GetState(void)
{
  return current_state;
}

// Get Last Response (for debugging)
char* ESP8266_GetLastResponse(void)
{
  return (char*) rx_buffer;
}

// Clear Response Buffer
void ESP8266_ClearBuffer(void)
{
  memset(rx_buffer, 0, sizeof(rx_buffer));
}
