#ifndef __HW_DRIVER_CLI_H__
#define __HW_DRIVER_CLI_H__

#include "hw_def.h"
#include "hw.h"
#include "log_def.h"
#include "log.h"

//드라이버가 외부(AP)에 제공할 인터페이스 정의. 의존성 역전 방지
typedef void (*cli_callback_t)(void);

void cliSetCtrlCHandler(cli_callback_t handler);

void cliInit();
void cliMain();
void cliPrintf(const char *fmt, ...);

void cliParseArgs(char* line_buf);
bool cliAdd(const char* cmd_str, void (*cmd_func)(uint8_t argc, char** argv));
void cliRunCommand();


#endif //__HW_DRIVER_CLI_H__