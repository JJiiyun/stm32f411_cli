#include "led.h"

void ledInit(void){
}

void ledOn(void){
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_SET);
}

void ledOff(void){
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
}

void ledToggle(void){
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
}

