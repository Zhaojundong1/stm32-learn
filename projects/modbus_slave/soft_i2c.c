/*
 * soft_i2c.c
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#include "soft_i2c.h"

/* ========== 基础延时 ==========
 * 72MHz 下一个空循环大约几纳秒，这里循环 20 次
 * 大约是 1 微秒量级，对应 I2C 速率 100kHz 左右
 * 不追求精确，只要不超过 400kHz 就行
 */
static void I2C_Delay(void)
{
    for (volatile uint32_t i = 0; i < 20; i++)  /* volatile 防止编译器把空循环优化掉 */
    {
        /* 什么都不做，纯耗时间 */
    }
}

/* ========== 四个基本动作 ==========
 * 注意：引脚配置成“开漏输出”后
 * 写 1 = 放手，让外部 4.7k 上拉电阻把线拉高
 * 写 0 = 真正把线拉到 GND
 */
static void SCL_Low(void)   { HAL_GPIO_WritePin(I2C_PORT, I2C_SCL_PIN, GPIO_PIN_RESET); }  /* SCL 拉低 */
static void SCL_High(void)  { HAL_GPIO_WritePin(I2C_PORT, I2C_SCL_PIN, GPIO_PIN_SET);   }  /* SCL 放手，被上拉拉高 */
static void SDA_Low(void)   { HAL_GPIO_WritePin(I2C_PORT, I2C_SDA_PIN, GPIO_PIN_RESET); }  /* SDA 拉低 */
static void SDA_High(void)  { HAL_GPIO_WritePin(I2C_PORT, I2C_SDA_PIN, GPIO_PIN_SET);   }  /* SDA 放手，被上拉拉高 */

/* 读 SDA 线上真实的电平，返回 0 或 1 */
static uint8_t SDA_Read(void)
{
    return HAL_GPIO_ReadPin(I2C_PORT, I2C_SDA_PIN);
}

/* ========== 初始化 ========== */
void SoftI2C_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};     /* 局部结构体，先清零 */

    __HAL_RCC_GPIOB_CLK_ENABLE();               /* 打开 GPIOB 的时钟，否则后面写寄存器无效 */

    /* 关键顺序：先把输出寄存器预置成 1，再切换成输出模式
     * 原因：开漏输出的 ODR 复位值是 0
     * 如果先切模式再写 1，切换的那一瞬间引脚会先被拉低
     * 在 SCL 或 SDA 上产生一个毛刺，可能被从机误判成 START
     */
    HAL_GPIO_WritePin(I2C_PORT, I2C_SCL_PIN | I2C_SDA_PIN, GPIO_PIN_SET);

    GPIO_InitStruct.Pin   = I2C_SCL_PIN | I2C_SDA_PIN;   /* 同时配置两个引脚 */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;          /* 开漏输出，两个设备才能共存 */
    GPIO_InitStruct.Pull  = GPIO_PULLUP;                  /* 打开内部弱上拉，外部 4.7k 是主力，这是保险 */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;         /* 高速档，边沿更陡 */
    HAL_GPIO_Init(I2C_PORT, &GPIO_InitStruct);            /* 真正写入寄存器 */

    I2C_Delay();                                          /* 等线稳定 */
}

/* ========== 起始条件 ==========
 * 要求：SCL 保持高电平期间，SDA 由高变低
 */
void SoftI2C_Start(void)
{
    SDA_High();     /* 先把 SDA 放手，确保它是高 */
    I2C_Delay();
    SCL_High();     /* SCL 也放手拉高，此时总线是空闲态 */
    I2C_Delay();
    SDA_Low();      /* SCL 高时把 SDA 拉低 —— 这就是起始条件的那一下 */
    I2C_Delay();
    SCL_Low();      /* 把 SCL 拉低，钳住总线，准备开始发数据 */
    I2C_Delay();
}

/* ========== 停止条件 ==========
 * 要求：SCL 保持高电平期间，SDA 由低变高
 */
void SoftI2C_Stop(void)
{
    SDA_Low();      /* 先确保 SDA 是低 */
    I2C_Delay();
    SCL_High();     /* 把 SCL 放手拉高 */
    I2C_Delay();
    SDA_High();     /* SCL 高时把 SDA 放手 —— 上升沿就是停止条件 */
    I2C_Delay();
}

/* ========== 发送一个字节 ==========
 * 返回值：0 表示收到 ACK，1 表示收到 NACK
 */
uint8_t SoftI2C_WriteByte(uint8_t data)
{
    uint8_t i;          /* 循环变量 */
    uint8_t ack;        /* 保存应答结果 */

    for (i = 0; i < 8; i++)                 /* 一个字节 8 位，逐位发送 */
    {
        if (data & 0x80)                    /* 取最高位，判断这一位是 1 还是 0 */
        {
            SDA_High();                     /* 该位是 1：放手，线被上拉拉高 */
        }
        else
        {
            SDA_Low();                      /* 该位是 0：把线拉到 GND */
        }
        data <<= 1;                         /* 左移一位，把下一位挪到最高位上来 */
        I2C_Delay();                        /* 等数据线稳定 */

        SCL_High();                         /* SCL 拉高，从机就在此刻采样这一位 */
        I2C_Delay();                        /* 保持高电平一段时间，满足从机的采样要求 */

        SCL_Low();                          /* SCL 拉低，进入允许改数据的窗口 */
        I2C_Delay();
    }

    /* ===== 第 9 个时钟：应答位 ===== */
    SDA_High();         /* 主机放手 SDA，把控制权交给从机 */
    I2C_Delay();
    SCL_High();         /* 第 9 个时钟高电平 */
    I2C_Delay();
    ack = SDA_Read();   /* 此刻读 SDA：0 = 从机拉低了，是 ACK；1 = 没人理，是 NACK */
    SCL_Low();          /* 时钟拉低，结束应答位 */
    I2C_Delay();

    return ack;         /* 把结果返回给调用者 */
}

/* ========== 读一个字节 ==========
 * 参数 ack：1 = 读完这一字节后主机回 ACK（表示还要下一个）
 *           0 = 读完这一字节后主机回 NACK（表示这是最后一个，够了）
 * 返回值：从机发过来的 8 位数据
 */
uint8_t SoftI2C_ReadByte(uint8_t ack)
{
    uint8_t i;                  /* 循环变量 */
    uint8_t data = 0;           /* 用来拼接收到的 8 位数据 */

    SDA_High();                 /* 主机先放手 SDA，把线交给从机驱动 */
    I2C_Delay();

    for (i = 0; i < 8; i++)     /* 8 个时钟，读 8 位 */
    {
        data <<= 1;             /* 左移一位，把最低位空出来给新的一位 */

        SCL_High();             /* 拉高时钟，从机就在这一刻把一位放到 SDA 上 */
        I2C_Delay();            /* 等线稳定 */

        if (SDA_Read())         /* 采样 SDA 的电平 */
        {
            data |= 0x01;       /* 如果读到高电平，把最低位置 1 */
        }
                                    /* 读到低电平就保持 0，不用做任何事 */
        SCL_Low();              /* 时钟拉低，进入下一轮 */
        I2C_Delay();
    }

    /* ===== 第 9 个时钟：主机发应答 ===== */
    if (ack)
    {
        SDA_Low();              /* 要 ACK：主机把 SDA 拉低，告诉从机“我还要” */
    }
    else
    {
        SDA_High();             /* 要 NACK：主机放手，告诉从机“到此为止” */
    }
    I2C_Delay();

    SCL_High();                 /* 输出第 9 个时钟，让从机采样到主机的应答 */
    I2C_Delay();
    SCL_Low();                  /* 时钟结束 */
    I2C_Delay();
    SDA_High();                 /* 释放 SDA，恢复总线待机 */

    return data;                /* 返回拼好的字节 */
}

