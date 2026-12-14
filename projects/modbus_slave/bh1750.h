/*
 * bh1750.h
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#ifndef INC_BH1750_H_
#define INC_BH1750_H_

#include "main.h"

/* BH1750 的几条常用指令（数据手册里的命令码） */
#define BH1750_POWER_ON     0x01    /* 上电唤醒，芯片默认是掉电模式，必须发这一条才能用 */
#define BH1750_CONT_H_RES   0x10    /* 连续高分辨率模式：1 lx 精度，每 120ms 更新一次 */
#define BH1750_ONE_H_RES    0x20    /* 单次高分辨率模式：测完自动回掉电，省电 */

void     BH1750_Init(void);         /* 唤醒并设成连续测量模式 */
uint16_t BH1750_ReadRaw(void);      /* 读出 16 位原始值 */

#endif /* INC_BH1750_H_ */
