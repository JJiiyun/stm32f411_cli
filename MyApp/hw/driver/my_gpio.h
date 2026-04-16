#ifndef _HW_DRIVER_MY_GPIO_H_
#define _HW_DRIVER_MY_GPIO_H_

#include "hw_def.h"
#include "adc.h"
#include "stm32f411xe.h"
#include "stm32f4xx_hal_gpio.h"
// port num : 0=A , 1=B , ... , 7=H
bool gpioExtWrite(uint8_t port_idx, uint8_t pin_num, uint8_t state);
int8_t gpioExtRead(uint8_t port_idx, uint8_t pin_num);


#endif // _HW_DRIVER_MY_GPIO_H_