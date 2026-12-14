/*
 * debug.c
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#include "debug.h"                    // 自己的声明（含 MB_DEBUG 开关）
#include <stdio.h>                    // vsnprintf / sprintf
#include <stdarg.h>                   // va_list / va_start / va_end
#include <string.h>                   // strlen

extern UART_HandleTypeDef huart1;     // huart1 定义在 main.c，这里只声明

#if MB_DEBUG                          // 只有打开了调试才编译下面这些函数

void DBG_Impl(const char *fmt, ...)   // 格式化打印的真身
{
    static char s[160];               // 静态缓冲，不占栈
    va_list ap;                       // 可变参数游标
    va_start(ap, fmt);                // 从 fmt 之后开始
    vsnprintf(s, sizeof(s), fmt, ap); // 格式化到 s
    va_end(ap);                        // 收尾
    HAL_UART_Transmit(&huart1, (uint8_t *)s, strlen(s), 200);   // 发出去
}

void DBG_Hex_Impl(const char *tag, uint8_t *d, uint16_t n)      // 十六进制打印的真身
{
    static char s[300];               // 能放约 90 个字节
    int p = 0;                        // 写指针

    p += sprintf(s + p, "%s %d:", tag, n);      // 标题 + 长度

    for (uint16_t i = 0; i < n; i++)            // 逐字节
    {
        if (p > (int)sizeof(s) - 6)             // 快满了
            break;                              // 停手，防溢出
        p += sprintf(s + p, " %02X", d[i]);     // 空格 + 两位十六进制
    }

    sprintf(s + p, "\r\n");                     // 换行
    HAL_UART_Transmit(&huart1, (uint8_t *)s, strlen(s), 200);   // 一次发出
}

#endif                                // MB_DEBUG 结束


