/*
 * modbus.h
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#ifndef INC_MODBUS_H_
#define INC_MODBUS_H_

#include "stm32f1xx_hal.h"            // 基础类型

#define MB_SLAVE_ADDR   0x01          // 本机从机地址，主机必须发 01 才会理它
#define MB_FRAME_MAX    256           // 单帧最大字节数，Modbus RTU 上限就是 256

uint16_t CRC16(uint8_t *buf, uint16_t len);   // CRC 计算，公开出去给 main.c 的自测函数用
void MB_Init(void);                           // 协议层初始化（目前只有寄存器表）
void MB_Poll(void);                           // 主循环里反复调用：取帧、校验、分发、回包

#endif /* INC_MODBUS_H_ */
