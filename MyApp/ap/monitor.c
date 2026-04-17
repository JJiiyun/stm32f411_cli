#include "monitor.h"

typedef enum {
    MONITOR_MODE_OFF = 0,
    MONITOR_MODE_BINARY,
    MONITOR_MODE_ASCII
} monitor_mode_t;

static monitor_packet_t g_packet;
static osMutexId_t monitor_mtx = NULL;
static monitor_mode_t current_monitor_mode = MONITOR_MODE_OFF;

// 의존성 역전을 위한 함수 포인터와 변수
static uint32_t g_monitor_period = 0;
static monitor_sync_cb_t g_sync_handler = NULL;

void monitorSetSyncHandler(monitor_sync_cb_t handler) {
    g_sync_handler = handler; // ap.c에서 전달한 콜백 함수 등록
}

uint32_t monitorGetPeriod(void) {
    return g_monitor_period;
}

void monitorSetPeriod(uint32_t period) {
    g_monitor_period = period;
    
    // 주기가 변경되었음을 ap.c(상위 모듈)에 알림
    if (g_sync_handler != NULL) {
        g_sync_handler(period);
    }
}

void monitorOff(void) {
    current_monitor_mode = MONITOR_MODE_OFF;
    monitorSetPeriod(0); // 주기를 0으로 만들어 상위 모듈의 센서 가동 중지
}

static void cliMonitor(uint8_t argc, char** argv) {
    if (argc >= 2) {
        if (strcmp(argv[1], "on") == 0) {          
            uint32_t period = 1000; // 기본 주기 1초(1000ms)
            if (argc >= 3) {
                period = atoi(argv[2]); // 사용자가 주기를 입력한 경우
            }
            
            current_monitor_mode = MONITOR_MODE_ASCII;
            monitorSetPeriod(period); // 함수 포인터 실행됨
            
            LOG_INF("Monitoring Mode : ON (ASCII), Period: %d ms", period);
            return;
        } else if (strcmp(argv[1], "off") == 0) {  
            monitorOff();
            LOG_INF("Monitoring Mode : OFF (Text Mode Restored)");
            return;
        }
    }

    cliPrintf("Usage: mon [on|off] [period_ms]\r\n");
    if (current_monitor_mode == MONITOR_MODE_ASCII)
        LOG_INF("Current Mode : ON (ASCII) / Period : %d ms", g_monitor_period);
    else
        LOG_INF("Current Mode : OFF");
}

void monitorInit(void) {
    memset(&g_packet, 0, sizeof(g_packet));
    
    if (monitor_mtx == NULL)
        monitor_mtx = osMutexNew(NULL);
        
    cliAdd("mon", cliMonitor);
}

bool isMonitoringOn(void) {
    return (current_monitor_mode != MONITOR_MODE_OFF);
}

void monitorUpdateValue(SensorID id, DataType type, void *p_val) {
    if (monitor_mtx == NULL) return;

    osMutexAcquire(monitor_mtx, osWaitForever);

    int target_idx = -1;
    for (int i = 0; i < g_packet.count; i++) {
        if (g_packet.nodes[i].id == (uint8_t)id) {
            target_idx = i;
            break;
        }
    }

    // 새로운 센서 등록
    if (target_idx == -1) {
        if (g_packet.count < MAX_SENSOR_NODES) {
            target_idx = g_packet.count;
            g_packet.nodes[target_idx].id = (uint8_t)id;
            g_packet.count++;
        }
        else {
            osMutexRelease(monitor_mtx);
            return;
        }
    }

    g_packet.nodes[target_idx].type = (uint8_t)type;

    // 데이터 타입에 맞춰 union에 값 복사
    if (type == TYPE_UINT8 || type == TYPE_BOOL) {
        g_packet.nodes[target_idx].value.u8_val[0] = *(uint8_t *)p_val;
    } else if (type == TYPE_FLOAT) {
        g_packet.nodes[target_idx].value.f_val = *(float *)p_val;
    } else if (type == TYPE_INT32) {
        g_packet.nodes[target_idx].value.i_val = *(int32_t *)p_val;
    } else {
        g_packet.nodes[target_idx].value.u_val = *(uint32_t *)p_val;
    }

    osMutexRelease(monitor_mtx);
}

void monitorSendPacket(void){
    if(current_monitor_mode == MONITOR_MODE_OFF || monitor_mtx == NULL) return;
    
    osMutexAcquire(monitor_mtx, osWaitForever);
    
    if (current_monitor_mode == MONITOR_MODE_ASCII) {
        char tx_buf[256] = {0};
        uint32_t len = 0;

        // 시작 기호 및 센서 개수 추가 (ex: "$2")
        len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "$%d", g_packet.count);

        for (int i = 0; i < g_packet.count; i++) {
            uint8_t id   = g_packet.nodes[i].id;
            uint8_t type = g_packet.nodes[i].type;

            // id와 type 추가 (ex: ",10:2:")
            len += snprintf(tx_buf + len, sizeof(tx_buf) - len, ",%d:%d:", id, type);

            // value 추가
            if (type == TYPE_UINT8 || type == TYPE_BOOL) {
                len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "%u",  g_packet.nodes[i].value.u8_val[0]);
            } else if (type == TYPE_INT32) {
                len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "%ld", g_packet.nodes[i].value.i_val);
            } else if (type == TYPE_FLOAT) {
                len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "%.2f", g_packet.nodes[i].value.f_val); // 소수점 2자리
            } else {
                len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "%lu", g_packet.nodes[i].value.u_val);
            }
        }

        // 끝 기호 추가 (ex: "#\r\n")
        len += snprintf(tx_buf + len, sizeof(tx_buf) - len, "#\r\n");
        
        uartWrite(0, (uint8_t*)tx_buf, len);
    }

    osMutexRelease(monitor_mtx);
}