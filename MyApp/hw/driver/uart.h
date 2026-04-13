#ifndef __HW_DRIVER_UART_H_
#define __HW_DRIVER_UART_H_

#include "hw_def.h"

bool uartInit(void);
bool uartOpen(uint8_t channel, uint32_t baudrate);
bool uartClose(uint8_t channel);
uint32_t uartWrite(uint8_t channel, uint8_t *p_data, uint32_t length);
uint32_t uartPrintf(uint8_t ch, const char *fmt, ...);
uint8_t uartRead(uint8_t ch);

#endif