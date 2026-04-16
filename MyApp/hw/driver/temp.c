#include "temp.h"
#include "adc.h"
#include "stm32f4xx_hal_adc.h"
#include <stdint.h>

static volatile uint32_t adc_dma_buf[1]; //지금은 1개만 와서

bool tempInit() {
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buf, 1);
    return true;
}

float tempReadAuto() {
    uint32_t adc_val = adc_dma_buf[0];
    // polling 방식 대신 메모리에서 읽어오기 (single은 polling)
    float vsense = (adc_val / 4095.0f) * 3.3f;
    float temp_celcius = ((vsense-0.76f) / 0.0025f) + 25.0f;
    
    return temp_celcius;

}

float tempReadSingle() {
    uint32_t adc_val = 0;
    HAL_ADC_Start(&hadc1);
    
    if(HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK) {
        adc_val = HAL_ADC_GetValue(&hadc1);
    }
 
    float vsense = (adc_val / 4095.0f) * 3.3f;
    float temp_celcius = ((vsense-0.76f) / 0.0025f) + 25.0f;
 
    return temp_celcius;
}

void tempStartAuto() {
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buf, 1);
}

void tempStopAuto() {
    HAL_ADC_Stop_DMA(&hadc1);
}