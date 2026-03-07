# STM32 NodeMCU ESP8266 IP AT Command Project

![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)
[![STM32](https://img.shields.io/badge/STM32-F103C8T6-blue)](https://www.st.com/en/microcontrollers-microprocessors/stm32f103c8.html)
[![CubeIDE](https://img.shields.io/badge/IDE-STM32CubeIDE-darkblue)](http://st.com/en/development-tools/stm32cubeide.html)
[![ESP8266](https://img.shields.io/badge/NodeMCU-ESP8266-orange)](https://www.espressif.com/en/products/socs/esp8266)

## Project Overview

A robust C driver library that enables STM32 microcontrollers to connect to WiFi networks using an ESP8266 module (NodeMCU) via standard AT commands. This project provides a clean, reusable API for WiFi connectivity in embedded systems.

While NodeMCU is powerful enough to build complete IoT projects on its own, the objective here is different: **use NodeMCU strictly as a WiFi modem** controlled entirely by an STM32. The NodeMCU runs AT firmware and acts as a slave device - the STM32 sends commands, and the ESP8266 executes them. This approach lets you leverage the STM32's processing power while adding WiFi connectivity through a simple UART interface.

I had this module available, so I used it for demonstration - but the code works with any ESP8266 module running AT firmware.

## Video Demonstrations

https://github.com/user-attachments/assets/dbce4fbd-9232-4349-a6b2-657dd52cdb27

*Hardware Connection*

https://github.com/user-attachments/assets/ffbd0b4b-3688-4bb0-8ef7-bbc035a9ca31

*UART Output showing device connecting to wifi and getting ip address*

## Project Schematic

![schematic diagram](https://github.com/user-attachments/assets/6c5f4e55-692b-443c-bb82-c000e2a8ac29)

## Hardware Components

| Component | Quantity | Purpose |
|-----------|----------|---------|
| STM32F103C8T6 "Blue Pill" | 1 | Main microcontroller running the application |
| NodeMCU ESP8266 | 1 | WiFi module running AT firmware (acts as modem) |
| ST-Link V2 Programmer | 1 | For flashing/debugging STM32 |
| USB to UART Converter | 1 | For debug output (USART2) |

## Pin Configuration

### STM32 to NodeMCU (USART1)

| STM32 Pin | Function | NodeMCU Pin | Notes |
|-----------|----------|-------------|-------|
| **PA9** | USART1 TX | **RX** | STM32 transmits, NodeMCU receives |
| **PA10** | USART1 RX | **TX** | STM32 receives, NodeMCU transmits |
| **GND** | Ground | **GND** | **Must be connected!** |
| **3.3V** | Power | **VCC** | Optional if NodeMCU is USB-powered |

### Debug Output (USART3)

| STM32 Pin | Function | USB-UART Converter | Purpose |
|-----------|----------|-------------------|---------|
| **PB10** | USART3 TX | RX | Send debug messages to PC |
| **PB11** | USART3 RX | TX | (Optional) Receive from PC |
| **GND** | Ground | GND | Common ground |

## ESP8266 Driver

### Driver Architecture
```
┌─────────────────┐
│   Application   │  (main.c)
└────────┬────────┘
         │ API Calls
         ▼
┌─────────────────┐
│   ESP8266 Driver│  (esp8266.c)
│  ┌─────────────┐│
│  │ AT Command  ││
│  │  Engine     ││
│  └─────────────┘│
│  ┌─────────────┐│
│  │ IP Parser   ││
│  └─────────────┘│
└────────┬────────┘
         │ HAL UART
         ▼
┌─────────────────┐
│    ESP8266      │
│   WiFi Module   │
└─────────────────┘
```

### Driver Workflow

The driver follows a simple but robust workflow:
1. Initialization Phase
    - Test communication with AT command
    - Disable echo with ATE0 for cleaner responses

2. WiFi Connection Phase
    - Set station mode with AT+CWMODE=1
    - Connect to network with AT+CWJAP="SSID","PASSWORD"
    - Wait for WIFI CONNECTED response

3. IP Acquisition Phase
    - Request IP with AT+CIFSR
    - Parse STAIP,"xxx.xxx.xxx.xxx" from response
    - Retry up to 3 times if IP is 0.0.0.0

> **NOTE**: Remove all debug `printf` statements before use. The debug prints in this code are for demonstration only. They slow down execution, can cause timing issues, and may expose sensitive data like MAC addresses. Use status returns instead and let your application handle any necessary printing.

## Getting Started

### Software Prerequisites

| Software | Version | Purpose |
|----------|---------|---------|
| STM32CubeIDE | v1.13.0+ | IDE for development and flashing |
| STM32 HAL Library | Built-in | Hardware abstraction layer |
| Serial Terminal | Any (PuTTY, Arduino IDE, Hterm) | For debugging via USART3 |
| ESP8266 AT Firmware | Official or AI-Thinker | Must be flashed to NodeMCU first |

### Setting Up the ESP8266

Before connecting to STM32, ensure the NodeMCU has AT firmware:

1. **Test with PC** using USB and serial terminal:
    ```
    AT 
    OK

    AT+CWMODE=1
    OK

    AT+GMR
    AT version:...
    ```

2. If the NodeMCU has Lua firmware, you'll need to **flash AT firmware first**. The AI-Thinker firmware works well with NodeMCU boards.

### Installation

1. Clone the repository
```bash
git clone https://github.com/rubin-khadka/STM32_ESP8266_IP_ATCommand.git
```
2. Open in STM32CubeIDE
    - `File` → `Import...`
    - `General` → `Existing Projects into Workspace` → `Next`
    - Select the project directory
    - Click `Finish`    

3. In main.c, update your WiFi credentials:
```c
// Change these to match network, Line 115
ESP_ConnectWiFi("username", "password", ip_buf, sizeof(ip_buf))
```

4. Build & Flash
    - Build: `Ctrl+B`
    - Debug: `F11`
    - Run: `F8` (Resume)

## Resources
- [STM32F103 Datasheet](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf)
- [STM32F103 Reference Manual](https://www.st.com/resource/en/reference_manual/rm0008-stm32f101xx-stm32f102xx-stm32f103xx-stm32f105xx-and-stm32f107xx-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
- [ESP8266 AT Command Set](https://docs.espressif.com/projects/esp-at/en/latest/esp32/AT_Command_Set/index.html)
- [NodeMCU Documentation](https://nodemcu.readthedocs.io/en/release/)
- [Flashing AT Firmware to NodeMCU](https://docs.ai-thinker.com/en/esp8266/)

## Project Status
- **Status**: Complete
- **Version**: v1.0
- **Last Updated**: March 2026

## Contact
**Rubin Khadka Chhetri**  
📧 rubinkhadka84@gmail.com <br>
🐙 GitHub: https://github.com/rubin-khadka