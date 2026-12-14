/*
 * debug.h
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#ifndef INC_DEBUG_H_
#define INC_DEBUG_H_

#include "stm32f1xx_hal.h"                     // 基础类型

/* ============================================================
 *  调试总开关
 *  1 = 打开：串口上会混入大量调试文本，适合用串口助手手动测
 *  0 = 关闭：串口上只有纯净的 Modbus 帧，接 Modbus Poll 必须用这个
 * ============================================================ */
#define MB_DEBUG   1                           // ← 接 Modbus Poll 前，把这行改成 0

#if MB_DEBUG                                   // 打开时：声明真函数，宏转过去

    void DBG_Impl(const char *fmt, ...);                        // 真身，实现在 debug.c
    void DBG_Hex_Impl(const char *tag, uint8_t *d, uint16_t n); // 真身

    #define DBG(...)      DBG_Impl(__VA_ARGS__)                 // 调用点看到的是这个宏
    #define DBG_Hex(...)  DBG_Hex_Impl(__VA_ARGS__)             // 原样转发参数

#else                                          // 关闭时：宏展开成空语句

    #define DBG(...)      do {} while (0)      // 编译后一行代码都不生成
    #define DBG_Hex(...)  do {} while (0)      // 参数也不会被求值，零开销

#endif

#endif /* INC_DEBUG_H_ */
