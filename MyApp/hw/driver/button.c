#include "button.h"

static bool is_enable = false;
void buttonInit(void) {
    is_enable = false; // 인터럽트가 발생하지 않도록 초기화
}

void buttonEnable(bool enable) {
    is_enable = enable;
}

bool buttonGetEnable(void) {
    return is_enable;
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
    if (is_enable == false) return; // 버튼 인터럽트가 활성화되지 않은 경우, 콜백 함수에서 바로 반환하여 인터럽트 처리를 하지 않도록 함.

    if (GPIO_Pin == B1_Pin) {
        // cliPrintf("\r\n [Button] B1 pressed!!\r\n");
        LOG_INF("[Button] B1 pressed!!\r\n");
    }
}
