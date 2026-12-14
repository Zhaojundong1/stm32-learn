/*
 * soft_i2c.h
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#ifndef INC_SOFT_I2C_H_
#define INC_SOFT_I2C_H_

#include "main.h"

/* 引脚定义：集中放在这里，将来换引脚只改这一处 */
#define I2C_SCL_PIN     GPIO_PIN_6      /* SCL 接 PB6 */
#define I2C_SDA_PIN     GPIO_PIN_7      /* SDA 接 PB7 */
#define I2C_PORT        GPIOB           /* 两根线都在 GPIOB */

/* BH1750 的 8 位地址（7 位地址 0x23 左移一位，最低位是读写标志） */
#define BH1750_ADDR_W   0x46            /* 0x23 << 1 | 0，写 */
#define BH1750_ADDR_R   0x47            /* 0x23 << 1 | 1，读 */

/* 对外提供的函数声明 */
void    SoftI2C_Init(void);             /* 初始化两条线为空闲高电平 */
void    SoftI2C_Start(void);            /* 产生起始条件 */
void    SoftI2C_Stop(void);             /* 产生停止条件 */
uint8_t SoftI2C_WriteByte(uint8_t data);/* 发一个字节，返回 0=ACK，1=NACK */
uint8_t SoftI2C_ReadByte(uint8_t ack);  /* 读一个字节，参数决定回 ACK 还是 NACK */

#endif /* INC_SOFT_I2C_H_ */
