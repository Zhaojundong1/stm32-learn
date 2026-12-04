#include <stdio.h>
#include <stdbool.h>

// 1. 状态：程序现在处于什么情况
typedef enum {
    STATE_OFF = 0,
    STATE_ON,
    STATE_BLINK,
    STATE_NUM
} State;

// 2. 事件：收到的命令字符
typedef enum {
    EVT_ON    = 'o',
    EVT_OFF   = 'f',
    EVT_BLINK = 's'
} Event;

// 3. 一条转移规则：当前状态 + 事件 → 动作 + 新状态
typedef struct {
    State  cur_state;
    Event  evt;
    void   (*action)(void);   // 存动作函数的地址
    State  next_state;
} Transition;

// 4. 动作函数（真正的函数体写在外面）
void do_led_on(void)    { printf("  >> 动作：开灯\n"); }
void do_led_off(void)   { printf("  >> 动作：关灯\n"); }
void do_led_blink(void) { printf("  >> 动作：开始闪烁\n"); }

// 5. 转移表：就是那张状态表，逐行写进去
Transition table[] = {
    { STATE_OFF,   EVT_ON,    do_led_on,    STATE_ON    },
    { STATE_OFF,   EVT_BLINK, do_led_blink, STATE_BLINK },
    { STATE_ON,    EVT_OFF,   do_led_off,   STATE_OFF   },
    { STATE_ON,    EVT_BLINK, do_led_blink, STATE_BLINK },
    { STATE_BLINK, EVT_OFF,   do_led_off,   STATE_OFF   },
    { STATE_BLINK, EVT_ON,    do_led_on,    STATE_ON    },
    { STATE_BLINK, EVT_BLINK, do_led_off,   STATE_OFF   },

};

#define TABLE_LEN (sizeof(table) / sizeof(table[0]))

State current = STATE_OFF;   // 程序一开始在"灭"

const char *state_name(State s) {
    switch (s) {
        case STATE_OFF:   return "灭(OFF)";
        case STATE_ON:    return "亮(ON)";
        case STATE_BLINK: return "闪烁(BLINK)";
        default:          return "未知";
    }
}

// 6. 收到一个事件，查表
void state_machine(Event evt) {
    for (int i = 0; i < TABLE_LEN; i++) {
        if (table[i].cur_state == current && table[i].evt == evt) {
            table[i].action();              // 执行动作
            current = table[i].next_state;  // 切到新状态
            return;
        }
    }
    printf("  >> 无效命令，状态不变\n");
}

int main(void) {
    char ch;
    printf("状态机测试：o=开灯 f=关灯 s=闪烁，q=退出\n");
    printf("初始状态：%s\n", state_name(current));

    while (1) {
        printf("\n请输入命令(o/f/s/q)：");
        if (scanf(" %c", &ch) != 1) break;
        if (ch == 'q') break;

        printf("收到事件：'%c'，之前状态：%s\n", ch, state_name(current));
        state_machine((Event)ch);
        printf("切换后状态：%s\n", state_name(current));
    }

    printf("退出。\n");
    return 0;
}
