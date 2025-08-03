#pragma once
#include "main.h"
#include "gpio.h"
#include "usart.h"
#include "tim.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// 全部通信接口
// UART1 UART2 UART6 I2C1-EXT I2C3-AHT10-BMP280
// SPI1-G01 SPI2-IMU-EXT SPI3-LCD
// BUTTON1 BUTTON2
// LED1 LED2 LED3

#define LED1_ON()   HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET)
#define LED1_OFF()  HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET)
#define LED2_ON()   HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET)
#define LED2_OFF()  HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET)
#define LED3_ON()   HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_RESET)
#define LED3_OFF()  HAL_GPIO_WritePin(LED3_GPIO_Port, LED3_Pin, GPIO_PIN_SET)

#define BUTTON1()   HAL_GPIO_ReadPin(BUTTON1_GPIO_Port, BUTTON1_Pin)
#define BUTTON2()   HAL_GPIO_ReadPin(BUTTON2_GPIO_Port, BUTTON2_Pin)

// SYSTEM
void system_init(void);
void system_loop(void);
void led_init_show(void);
// DEBUG
void slog(const char *fmt, ...);
void slog_dma(const char *fmt, ...);
void debug_uart_tx(uint8_t *buffer, uint32_t len);
void debug_uart_tx_dma(uint32_t buffer_addr, uint32_t len);
void debug_uart_tx_dma_cplt_callback(void);
void debug_uart_tx_dma_enable(void);
void debug_uart_tx_dma_disable(void);
void debug_uart_configure_tx_dma(uint32_t buffer_addr, uint32_t len);
// CRSF
void crsf_callback(void);
void crsf_process(void);
void crsf_start(void);
// SYSTEM TICK
void system_tick_start(void);
void system_tick_callback(void);
uint32_t millis(void);
void handle_systick_led(void);

