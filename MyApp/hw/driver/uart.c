#include "uart.h"
#include "stm32f4xx_hal_rcc_ex.h"
#include "usart.h"
#include "stm32f4xx_hal_uart.h"
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
extern UART_HandleTypeDef huart2;


#define TIMEOUT 100
#define UART_RX_BUF_LENGTH 256

static uint8_t rx_buf[UART_RX_BUF_LENGTH];
static uint32_t rx_buf_head;
static uint32_t rx_buf_tail; // static 이니까 명시적 초기화 안해도 됨
static uint8_t rx_data;


bool uartInit(void){ 
    HAL_UART_Receive_IT(&huart2, &rx_data, 1);
    return uartOpen(0, 9600);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
    if(huart->Instance == USART2) {
        uint32_t next_head = (rx_buf_head + 1) % UART_RX_BUF_LENGTH;
        if(next_head != rx_buf_tail) {
            rx_buf[rx_buf_head] = rx_data;
            rx_buf_head = next_head;
        }
        HAL_UART_Receive_IT(&huart2, &rx_data, 1);
    }
}
int32_t uartAvailable(void){

    if (rx_buf_head >= rx_buf_tail)
        return rx_buf_head - rx_buf_tail;
    else
        return UART_RX_BUF_LENGTH - rx_buf_tail + rx_buf_head;
}

bool uartOpen(uint8_t channel, uint32_t baudrate){
    if(huart2.Init.BaudRate != baudrate)
        huart2.Init.BaudRate = baudrate;
    
    HAL_UART_DeInit(&huart2);
    HAL_UART_Init(&huart2);
    return true;
}

bool uartClose(uint8_t channel){
    HAL_UART_DeInit(&huart2);
    return true;
}

uint8_t uartRead(uint8_t ch){
    uint8_t ret = 0;
    if (rx_buf_head != rx_buf_tail) {
        ret = rx_buf[rx_buf_tail];
        rx_buf_tail = (rx_buf_tail + 1) % UART_RX_BUF_LENGTH;
    }

    return ret;
}

uint32_t uartWrite(uint8_t channel, uint8_t *p_data, uint32_t length){
    // HAL 할 때는 매번 if로 확인해줘야 해
    if (HAL_UART_Transmit(&huart2, p_data, length, TIMEOUT) == HAL_OK)
        return length;
    return 0;
}

uint32_t uartPrintf(uint8_t ch, const char *fmt, ...) {
    char buf[128];
    uint32_t len;
    va_list args;

    va_start(args, fmt);

    len = vsnprintf(buf, sizeof(buf), fmt, args);

    va_end(args);

    return uartWrite(ch, (uint8_t *)buf, len);
}
