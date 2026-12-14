/*
 * ds18b20.h
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#ifndef INC_DS18B20_H_
#define INC_DS18B20_H_

#include "main.h"

/* 引脚定义：集中在这里，将来换引脚只改这一处 */
#define DS_PORT     GPIOA           /* DQ 接在 GPIOA */
#define DS_PIN      GPIO_PIN_1      /* 具体是 PA1 */

void    DS18B20_Init(void);         /* 配置 GPIO 为开漏输出 */
uint8_t DS18B20_Reset(void);        /* 复位总线，返回 0 表示检测到设备 */
void    DS18B20_WriteByte(uint8_t data);
uint8_t DS18B20_ReadByte(void);
int16_t DS18B20_ReadRaw(void);
void    DS18B20_StartConvert(void);
int16_t DS18B20_ReadResult(void);


#endif /* INC_DS18B20_H_ */
