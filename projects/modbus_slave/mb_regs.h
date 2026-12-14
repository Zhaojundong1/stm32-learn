/*
 * mb_regs.h
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#ifndef INC_MB_REGS_H_
#define INC_MB_REGS_H_

#include "stm32f1xx_hal.h"            // 提供 uint8_t / uint16_t

#define MB_REG_NUM  32                // 每张表开 32 个位置，即 40001~40032、30001~30032 等

extern uint16_t mb_holding[MB_REG_NUM];    // 保持寄存器：可读写，对应 4xxxx，主机最常用
extern uint16_t mb_input[MB_REG_NUM];      // 输入寄存器：只读，对应 3xxxx，放采集值
extern uint8_t  mb_coils[MB_REG_NUM];      // 线圈：可读写，对应 0xxxx，一个字节存一个开关量
extern uint8_t  mb_discrete[MB_REG_NUM];   // 离散输入：只读，对应 1xxxx，一个字节存一个开关量

void MB_Regs_Init(void);              // 上电时把四张表清空并填入测试数据

#endif /* INC_MB_REGS_H_ */
