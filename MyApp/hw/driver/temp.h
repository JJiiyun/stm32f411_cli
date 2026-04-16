#ifndef _HW_DRIVER_TEMP_H_
#define _HW_DRIVER_TEMP_H_
#include "hw_def.h"
#include "adc.h"
#include "stm32f4xx_hal_adc.h"

bool tempInit();
float tempRead(); // float는 펌웨어에 항상 추가해주어야 한다..

#endif