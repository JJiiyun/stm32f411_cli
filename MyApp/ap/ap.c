#include "ap.h"
#include "uart.h"

void apInit(void){
    hwInit();
}

void apMain(void){
    uartPrintf(0, "Hello, World! %d\r\n", 10);
    while(1) {
        // uartWrite(0,(uint8_t *)"HELLO", 5);
        if (uartAvailable(0) > 0) {
            uint8_t data = uartRead(0);
            uartPrintf(0, "Received: %c\r\n", data);
        }
        uartRead(0);
    }
}