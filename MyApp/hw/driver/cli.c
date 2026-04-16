#include "cli.h"


#define CLI_LINE_BUF_MAX 128
#define CLI_CMD_LIST_MAX 32
#define CLI_CMD_ARG_MAX  4
#define CLI_HIST_MAX 8

typedef struct _cli_cmd_t{
    char cmd_str[16];
    void (*cmd_func)(uint8_t argc, char **argv);
}cli_cmd_t;


static cli_cmd_t cli_cmd_list[CLI_CMD_LIST_MAX];
static uint8_t cli_cmd_count=0;

static uint8_t cli_argc=0;
static char *cli_argv[CLI_CMD_ARG_MAX];
static char cli_line_buf[CLI_LINE_BUF_MAX];
static uint16_t cli_line_idx=0;

static char cli_history_buf[CLI_HIST_MAX][CLI_LINE_BUF_MAX];
/*
방향키를 누르면 아스키코드가 3개정도 눌림.
그래서 esc_state로 방향키 입력을 처리한다. esc_state가 0이면 일반 입력, 1이면 ESC가 입력된 상태, 2이면 ESC 다음에 [가 입력된 상태로 방향키 입력이 들어올 수 있는 상태로 본다.
방향키 입력이 들어오면 히스토리 버퍼의 내용을 현재 라인 버퍼로 복사하고, 현재 라인 버퍼의 길이를 계산해서 cli_line_idx에 저장한다. 그리고 복사된 현재 라인 버퍼의 내용을 출력한다.
*/

static uint8_t cli_hist_count = 0;
static uint8_t cli_hist_write = 0;
static uint8_t cli_hist_depth = 0;

typedef enum{
    CLI_STATE_NORMAL = 0,
    CLI_STATE_ESC_RCVD,
    CLI_STATE_BRACKET_RCVD
}cli_input_state_t;

static cli_input_state_t input_state = CLI_STATE_NORMAL;
static cli_callback_t ctrl_c_handler = NULL;


// refactoring CLI Function
static void handleEnterKey(void) {
    cliPrintf("\r\n");
    cli_line_buf[cli_line_idx] = '\0';

    if (cli_line_idx > 0) {
        strncpy(cli_history_buf[cli_hist_write], cli_line_buf, CLI_LINE_BUF_MAX);
        cli_hist_write = (cli_hist_write + 1) % CLI_HIST_MAX;
        cli_hist_count = (cli_hist_count < CLI_HIST_MAX) ? cli_hist_count + 1 : CLI_HIST_MAX;
        cli_hist_depth = 0; // 깊이 초기화
    }

    cliParseArgs(cli_line_buf);
    cliRunCommand();

    cliPrintf("CLI> ");
    cli_line_idx = 0;
}

static void handleBackspace(void) {
    if (cli_line_idx > 0) {
        cli_line_idx--;
        cliPrintf("\b \b");
    }
}

static void handleCharInsert(uint8_t c) {
    cliPrintf("%c", c);
    cli_line_buf[cli_line_idx++] = c;
    if(cli_line_idx>=CLI_LINE_BUF_MAX)
        cli_line_idx=0;
}

static void handleArrowKeys(uint8_t rx_data) {
    if (rx_data == 'A' || rx_data == 'B') {
        // 1. 현재 화면의 글자 싹 지우기
        for (int i = 0; i < cli_line_idx; i++) cliPrintf("\b \b");

        if (rx_data == 'A') {
            if (cli_hist_depth < cli_hist_count) cli_hist_depth++;
        } else {
            if (cli_hist_depth > 0) cli_hist_depth--;
        }
        
        // 2. 히스토리에서 명령어 가져오기
        if (cli_hist_depth > 0) {
            int idx = (cli_hist_write + CLI_HIST_MAX - cli_hist_depth) % CLI_HIST_MAX;
            strncpy(cli_line_buf, cli_history_buf[idx], CLI_LINE_BUF_MAX);
        } else {
            cli_line_buf[0] = '\0'; // 깊이 0이면 빈 칸
        }

        // 3. 화면에 출력하고 인덱스 업데이트
        cli_line_idx = strlen(cli_line_buf);
        cliPrintf("%s", cli_line_buf);
    }
}

static void processAnsiEscape(uint8_t rx_data) {
    // 특수 키 : ANSI Escape 상태 머신
    if (input_state == CLI_STATE_ESC_RCVD) {
        if (rx_data == '[') {
            input_state = CLI_STATE_BRACKET_RCVD;
        }
        else {
            input_state = CLI_STATE_NORMAL;
        }
    }
    else if (input_state == CLI_STATE_BRACKET_RCVD) {
        handleArrowKeys(rx_data);
        input_state = CLI_STATE_NORMAL;
    }
}

void cliMain(void) {
    uint8_t rx_data;

    if (uartReadBlock(0, &rx_data, osWaitForever) == true) {
        if(input_state != CLI_STATE_NORMAL) {
            processAnsiEscape(rx_data);
            return;
        }
    }
    
    switch(rx_data){
        case 0x03:
        // 함수포인터를 사용해 ap에 있는 함수를 가리키고 있음..
            if(ctrl_c_handler != NULL) ctrl_c_handler(); 
            cliPrintf("^C \r\nCLI> ");
            cli_line_idx = 0;
            break;
        case 0x1B:
            input_state = CLI_STATE_ESC_RCVD;
            break;
        case '\r':
        case '\n':
            handleEnterKey();
            break;
        case '\b':
        case 127:
            handleBackspace();
            break;
        default:
            if (32 <= rx_data && rx_data <= 126) {
                handleCharInsert(rx_data); // 아까 빼먹으신 인자(rx_data) 꼭 넣어주기!
            }
            break;
    }
}

// static을 붙인 이유: 이 파일에서만 사용될 수 있도록 . Init 은 외부에서도 가능
static void cliHelp (uint8_t argc, char* argv[]){
    cliPrintf("-------------CLI Commands--------------");
    for(uint8_t i=0; i<cli_cmd_count; i++){
        cliPrintf("%s \r\n", cli_cmd_list[i].cmd_str);

    }
    cliPrintf("---------------------------------------\r\n");

}

static void cliClear(uint8_t argc, char* argv[]){
    // 터미널 화면 전체 지우고 커서를 좌측으로 이동시키는.
    cliPrintf("\x1B[2J\x1B[H");

}

void cliInit() {
  ctrl_c_handler = NULL;
  cli_cmd_count = 0;
  cli_line_idx = 0;

  cliAdd("help", cliHelp);
  cliAdd("cls", cliClear);
  cliAdd("log", cliLog);
}

void cliSetCtrlCHandler(cli_callback_t handler) {
    ctrl_c_handler = handler;
}

void cliPrintf(const char *fmt, ...){
    char buf[128];
    uint32_t len;
    va_list args;

    va_start(args,fmt);

    len=vsnprintf(buf, 128, fmt, args);

    va_end(args);
    uartWrite(0,(uint8_t*)buf,len);
}
void cliParseArgs(char* line_buf){
    char *tok;
    cli_argc=0;
    tok=strtok(line_buf, " ");
    while(tok!=NULL && cli_argc<CLI_CMD_ARG_MAX){
        cli_argv[cli_argc++]=tok;
        tok=strtok(NULL, " ");
    }
}

void cliRunCommand(){
    if(cli_argc==0)
        return;

    bool is_found=false;
    for(uint8_t i=0; i<cli_cmd_count; i++){
        if(strcmp(cli_argv[0], cli_cmd_list[i].cmd_str)==0){
            is_found=true;
            cli_cmd_list[i].cmd_func(cli_argc, cli_argv);
            break;
        }
    }

    if(is_found==false){
        cliPrintf("Command Not Found \r\n");
    }
}
bool cliAdd(const char* cmd_str, void (*cmd_func)(uint8_t argc, char** argv)){
    if(cli_cmd_count>=CLI_CMD_LIST_MAX)
        return false;

    strncpy(cli_cmd_list[cli_cmd_count].cmd_str, cmd_str, strlen(cmd_str));

    cli_cmd_list[cli_cmd_count].cmd_func=cmd_func;
    cli_cmd_count++;

    return true;

}
