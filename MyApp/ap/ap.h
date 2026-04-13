#ifndef __AP_AP_H_
#define __AP_AP_H_
#include "hw.h"
#include "hw_def.h"

void apInit(void);
void apMain(void);
uint32_t uartAvailable(uint8_t ch);
#endif