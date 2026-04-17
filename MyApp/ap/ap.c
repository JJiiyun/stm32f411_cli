#include "ap.h"
#include "monitor.h"

static uint32_t led_toggle_period = 0;
static uint32_t temp_read_period = 0;

// 💡 [수정됨] 모니터링 전송 주기와 센서 작동 주기를 완전히 분리
void apMonitorSyncCallback(uint32_t period) {
    // 모니터링(mon on/off) 상태가 변할 때 호출됩니다.
    // 모니터링을 켰다고 해서 센서들이 강제로 측정되지 않도록 내부를 비웠습니다.
    // 센서는 사용자가 'temp 1000'이나 'led toggle 1000'을 입력해야만 작동합니다.
}

// Ctrl+C 눌렀을 때의 동작 (전체 시스템 비상 정지)
void apStopAutoTask(void) {
    led_toggle_period = 0;
    temp_read_period = 0;
    tempStopAuto();
    ledOff();
    monitorOff(); // 모니터링 패킷 전송 중단
}

void cliButton(uint8_t argc, char** argv){
    if (argc == 2) {
        if (strcmp(argv[1], "on") == 0) {
            buttonEnable(true);
            cliPrintf("%s\r\n", buttonGetEnable() ? "Button Enabled" : "Failed to Enable Button");
        }
        else if (strcmp(argv[1], "off") == 0) {
            buttonEnable(false);
            cliPrintf("%s\r\n", !(buttonGetEnable()) ? "Button Disabled" : "Failed to Disable Button");
        }
        else {
            cliPrintf("Invalid Command\r\n");
        }
    } else {
        cliPrintf("Usage: button [on|off]\r\n");
        cliPrintf("Status: %s\r\n", buttonGetEnable() ? "Enabled" : "Disabled");
    }
}

static bool isSafeAddress(uint32_t addr) {
    if (addr >= 0x08000000 && addr <= 0x0807FFFF) return true;
    if (addr >= 0x20000000 && addr <= 0x2001FFFF) return true;
    if (addr >= 0x1FFF0000 && addr <= 0x1FFF7A1F) return true;
    if (addr >= 0x40000000 && addr <= 0x5FFFFFFF) return true;
    return false;
}

void cliMd(uint8_t argc, char** argv){
    if(argc >= 2) {
        uint32_t addr = strtoul(argv[1], NULL, 16); 
        uint32_t length = 16;

        if (argc >= 3) {
            length = strtoul(argv[2], NULL, 0); 
        }

        for (uint32_t i = 0; i < length; i+=16) {
            cliPrintf("%08x : %02x\r\n", addr + i); 

            for(uint32_t j=0; j<16; j++) {
                if (i + j < length) {
                    uint32_t target_addr = addr + i + j;
                    if(isSafeAddress(target_addr)) {
                        uint8_t val = *((volatile uint8_t*)target_addr);
                        cliPrintf("%02X ", val);
                    } else {
                        cliPrintf("not valid address!! \r\n");
                        break;
                    }
                } else {
                    cliPrintf("    ");
                }
            }
            cliPrintf(" | ");

            for (uint32_t j = 0; j < 16; j++) {
                if (i + j < length) {
                    uint32_t target_addr = addr + i + j;
                    if(isSafeAddress(target_addr)) {
                        uint8_t val = *((volatile uint8_t*)target_addr);
                        if (val >= 0x20 && val <= 0x7E) {
                            cliPrintf("%c", val);
                        } else {
                            cliPrintf(".");
                        }
                    } else {
                        cliPrintf("not valid address!! \r\n");
                        break;
                    }
                }
            }
            cliPrintf("\r\n");
        }
    } else {
        cliPrintf("Usage: md [address(hex)] [length]\r\n");
        cliPrintf("       md 08000000 32\r\n");
    }
}

void cliGpio(uint8_t argc, char** argv){
    if (argc >= 3) {
        char port_char = tolower(argv[2][0]);
        int pin_num = atoi(&argv[2][1]);
        uint8_t port_idx = port_char - 'a'; 
        
        if(strcmp(argv[1], "read") == 0) {
            int8_t state = gpioExtRead(port_idx, pin_num);
            if(state < 0) cliPrintf("Invalid GPIO Pin\r\n");
            else cliPrintf("GPIO %c%d = %d\r\n", toupper(port_char), pin_num, state);
        } else if (strcmp(argv[1], "write") == 0 && argc == 4) {
            int val = atoi(argv[3]);
            if (gpioExtWrite(port_idx, pin_num, val)) {
                cliPrintf("GPIO %c%d set to %d\r\n", toupper(port_char), pin_num, val);
            } else {
                cliPrintf("Invalid Port or Pin\r\n");
            }
        } else {
            cliPrintf("Usage: GPIO Read [a~h][0~15]\r\n");
            cliPrintf("       GPIO Write [a~h][0~15] [0|1]\r\n");
        }
    }
}

void cliLed(uint8_t argc, char** argv){
    if(argc >= 2){
        if(strcmp(argv[1], "on")==0){
            led_toggle_period = 0;
            ledOn();
            LOG_INF("LED ON\r\n");
        } else if(strcmp(argv[1], "off")==0){
            led_toggle_period = 0;
            ledOff();
            LOG_INF("LED OFF\r\n");
        } else if(strcmp(argv[1], "toggle")==0){
            if (argc == 3) {
                led_toggle_period = atoi(argv[2]);
                if (led_toggle_period > 0) {
                    LOG_INF("LED auto toggle every %d ms\r\n", led_toggle_period);
                } else {
                    LOG_WRN("invalid period\r\n");
                }
            } else {
                led_toggle_period = 0;
                ledToggle();
                LOG_INF("LED TOGGLE\r\n");
            }
        } else{
            LOG_WRN("Invalid Command\r\n");
        } 
    } else{
        cliPrintf("Usage: led [on|off]\r\n");
        cliPrintf("       led toggle\r\n");
        cliPrintf("       led toggle [period]\r\n");
    }
}

void cliInfo(uint8_t argc, char** argv )
{
    uint32_t dev = HAL_GetDEVID();
    uint32_t uid0, uid1, uid2;
    uid0 = HAL_GetUIDw0();
    uid1 = HAL_GetUIDw1();
    uid2 = HAL_GetUIDw2();

    if(argc == 1) {
        cliPrintf("========================================================\r\n");
        cliPrintf(" HW Model    :   STM32F411\r\n");
        cliPrintf(" FW Version  :   1.0.0\r\n");
        cliPrintf(" Build Date  :   %s.%s\r\n", __DATE__, __TIME__);
        cliPrintf(" Serial Num  :   %08x-%08x-%08x\r\n", uid0, uid1, uid2);
        cliPrintf(" Device ID   :   %08x\r\n", dev);
        cliPrintf("========================================================\r\n");
    } else if(argc==2 || strcmp(argv[1],"uptime")==0){
        cliPrintf("System Uptime: %d ms \r\n", millis());  
    } else{
        cliPrintf("Usage: info\r\n");
        cliPrintf("       info [uptime]\r\n");
    }
}

void cliSys(uint8_t argc, char** argv){
    if(argc==2 && strcmp(argv[1], "reset")==0){
        NVIC_SystemReset();
    } else{
        cliPrintf("Usage: sys [reset]\r\n");
    }
}

void cliTemp(uint8_t argc, char **argv) {
    if (argc == 1) {
        if (temp_read_period > 0) {
            tempStopAuto();
        }
        temp_read_period = 0;
        float t = tempReadSingle();
        cliPrintf("current Temp: %.2f *C\r\n", t);
    } else if(argc == 2) {
        int period = atoi(argv[1]);
        if (period > 0) {
            tempStartAuto();
            temp_read_period = period;
            cliPrintf("Temperature Auto-Read Started (%d ms)\r\n", period);
        } else {
            tempStopAuto();
            cliPrintf("invalid period.\r\n");
        }
    } else {
        tempStopAuto();
        cliPrintf("Usage: temp\r\n");
        cliPrintf("       temp [period]\r\n");
    }
}

// 태스크 1: Default Task (명령어 입력 대기만 전담)
void StartDefaultTask(void *argument) {
    apInit();
    uartPrintf(0, "System Task Started\r\n");
    
    while(1){
        cliMain(); 
        osDelay(1); 
    }
}

// 태스크 2: LED 제어 및 값 업데이트
void ledSystemTask(void *argument) {
    while(1) {
        if (led_toggle_period > 0) {
            // 주기적 토글 동작
            ledToggle();
            bool led_state = ledGetStatus();
            if (isMonitoringOn()) {
                monitorUpdateValue(ID_OUT_LED_STATE, TYPE_BOOL, &led_state);
            }
            osDelay(led_toggle_period);
        } else {
            // 수동으로 led on / off 했을 때 패킷에 반영
            bool led_state = ledGetStatus();
            if (isMonitoringOn()) {
                monitorUpdateValue(ID_OUT_LED_STATE, TYPE_BOOL, &led_state);
            }
            osDelay(50);
        }
    }
}

// 태스크 3: 온도 센서 제어 및 값 업데이트 (💡 작동 안할 때는 패킷 갱신 안 함)
void tempSystemTask(void *argument) {
    while(1) {
        if (temp_read_period > 0) {
            float t = tempReadAuto(); 
            monitorUpdateValue(ID_ENV_TEMP, TYPE_FLOAT, &t);
            osDelay(temp_read_period);
        } else {
            // 온도를 읽지 않으므로 패킷 갱신 로직 생략 (초기값 0.00 유지됨)
            osDelay(50);
        }
    }
}

// 태스크 4: 모니터링 패킷 전송 전용 태스크
void monitorSystemTask(void *argument) {
    while(1) {
        if (isMonitoringOn()) {
            uint32_t period = monitorGetPeriod();
            if (period > 0) {
                monitorSendPacket();
                osDelay(period); 
            } else {
                osDelay(50);
            }
        } else {
            osDelay(50);
        }
    }
}

void apInit(void){
    hwInit();
    LOG_INF("Application Init... started\r\n");
    logInit();
    monitorInit();

    // 하위 모듈(monitor)에 상위 함수의 포인터를 전달 (의존성 역전)
    monitorSetSyncHandler(apMonitorSyncCallback);

    cliSetCtrlCHandler(apStopAutoTask);
    
    cliAdd("led", cliLed);
    cliAdd("info",cliInfo);
    cliAdd("sys", cliSys);
    cliAdd("gpio", cliGpio);
    cliAdd("md", cliMd);
    cliAdd("button", cliButton);
    cliAdd("temp", cliTemp);
}