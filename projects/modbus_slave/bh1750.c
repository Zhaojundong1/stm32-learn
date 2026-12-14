/*
 * bh1750.c
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#include "bh1750.h"
#include "soft_i2c.h"
#include "debug.h"

void BH1750_Init(void)
{
    uint8_t ack;                                    /* 存放每一步的应答结果 */

    DBG("--- BH1750 init start ---\r\n");           /* 打个开始标记，方便看日志 */

    /* ===== 事务 1：唤醒 ===== */
    SoftI2C_Start();                                /* 起始条件 */
    ack = SoftI2C_WriteByte(BH1750_ADDR_W);         /* 写地址 0x46 */
    DBG("1 addr_w  ack=%d\r\n", ack);               /* 0 才算通过 */
    ack = SoftI2C_WriteByte(BH1750_POWER_ON);       /* 发 0x01 唤醒 */
    DBG("2 poweron ack=%d\r\n", ack);               /* 0 才算通过 */
    SoftI2C_Stop();                                 /* 停止条件 */
    HAL_Delay(20);                                  /* 关键：给内部振荡器稳定时间，手册要求 */

    /* ===== 事务 2：设测量模式 ===== */
    SoftI2C_Start();                                /* 起始条件 */
    ack = SoftI2C_WriteByte(BH1750_ADDR_W);         /* 写地址 */
    DBG("3 addr_w  ack=%d\r\n", ack);
    ack = SoftI2C_WriteByte(BH1750_CONT_H_RES);     /* 发 0x10，连续高分辨率 */
    DBG("4 mode    ack=%d\r\n", ack);
    SoftI2C_Stop();                                 /* 停止条件 */
    HAL_Delay(180);                                 /* 等第一次测量完成，手册要求 120ms */

    /* ===== 事务 3：只验读地址能不能 ACK ===== */
    SoftI2C_Start();                                /* 起始条件 */
    ack = SoftI2C_WriteByte(BH1750_ADDR_R);         /* 读地址 0x47 */
    DBG("5 addr_r  ack=%d\r\n", ack);               /* 这一步单独验，不读数据 */
    SoftI2C_Stop();                                 /* 停止条件 */
    HAL_Delay(5);                                   /* 留够总线空闲时间 */

    DBG("--- BH1750 init end ---\r\n");
}

/* 读原始值：连续两个字节，高字节在前 */
uint16_t BH1750_ReadRaw(void)
{
    uint8_t  high;                                      /* 高字节 */
    uint8_t  low;                                       /* 低字节 */
    uint8_t  ack;                                       /* 读地址的应答结果 */
    uint8_t  retry;                                     /* 重试计数 */

    for (retry = 0; retry < 3; retry++)                 /* 最多试 3 次 */
    {
        SoftI2C_Start();                                /* 起始条件 */

        ack = SoftI2C_WriteByte(BH1750_ADDR_R);         /* 发读地址，这次要检查应答 */
        if (ack == 0)                                   /* 0 = 从机应答了，可以继续读 */
        {
            high = SoftI2C_ReadByte(1);                 /* 高字节，回 ACK */
            low  = SoftI2C_ReadByte(0);                 /* 低字节，回 NACK */
            SoftI2C_Stop();                             /* 停止条件 */

            return ((uint16_t)high << 8) | low;         /* 拼好返回 */
        }

        SoftI2C_Stop();                                 /* 没人应答，先释放总线 */
        HAL_Delay(5);                                   /* 等 5ms 再试 */
    }

    return 0xFFFF;                                      /* 三次都失败，返回错误标志 */
}


