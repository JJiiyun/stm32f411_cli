#ifndef __AP_AP_H_
#define __AP_AP_H_  
#include "FreeRTOS.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal.h"
#include "hw_def.h"
#include "bsp.h"    // millis?


void apInit(void);
void apMain(void);

#endif //__AP_AP_H_