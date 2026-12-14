/*
 * ds18b20.c
 *
 *  Created on: Dec 13, 2026
 *      Author: tao
 */

#include "ds18b20.h"
#include "debug.h"

/* ========== DWT 精确延时 ==========
 * 用内核自带的周期计数器，1 个计数 = 1 个 CPU 周期
 * 72MHz 下 72 个计数 = 1 微秒，完全不依赖编译器的循环展开
 */
static void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk; /* 打开跟踪单元，DWT 才有时钟 */
    DWT->CYCCNT = 0;                                 /* 计数器清零 */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;             /* 启动周期计数 */
}

static void DS_Delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;                              /* 记下起点 */
    uint32_t ticks = us * (SystemCoreClock / 1000000);          /* 换算成周期数：72MHz 下 1us = 72 */
    while ((DWT->CYCCNT - start) < ticks)                       /* 等到差值够 */
    {
        /* 空转，但这次是由硬件计数，精确无误 */
    }
}


/* DQ 拉低：开漏模式下写 0，真正把线拉到 GND */
static void DQ_Low(void)
{
    HAL_GPIO_WritePin(DS_PORT, DS_PIN, GPIO_PIN_RESET);
}

/* DQ 释放：开漏模式下写 1，引脚变高阻，被 4.7k 上拉拉高 */
static void DQ_High(void)
{
    HAL_GPIO_WritePin(DS_PORT, DS_PIN, GPIO_PIN_SET);
}

/* 读 DQ 线上真实电平 */
static uint8_t DQ_Read(void)
{
    return HAL_GPIO_ReadPin(DS_PORT, DS_PIN);
}

/* ========== 初始化 GPIO ========== */
void DS18B20_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};             /* 局部结构体清零 */

    DWT_Init();

    __HAL_RCC_GPIOA_CLK_ENABLE();                       /* 打开 GPIOA 时钟 */

    /* 同样先预置输出寄存器为 1，再切输出模式，避免切模式瞬间拉低产生毛刺 */
    HAL_GPIO_WritePin(DS_PORT, DS_PIN, GPIO_PIN_SET);

    GPIO_InitStruct.Pin   = DS_PIN;                     /* PA1 */
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_OD;        /* 开漏，1-Wire 的标准配置 */
    GPIO_InitStruct.Pull  = GPIO_PULLUP;                /* 内部弱上拉，外部 4.7k 是主力 */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;       /* 高速档，边沿更陡 */
    HAL_GPIO_Init(DS_PORT, &GPIO_InitStruct);           /* 写入寄存器 */

    DS_Delay_us(10);                                    /* 等线稳定 */
}

/* ========== 复位 + 检测存在脉冲 ==========
 * 这是 1-Wire 的“握手”：主机拉低很久，所有从机看到后一起回应
 * 返回 0：有人应答（存在脉冲出现）
 * 返回 1：没人应答（线没接好、没供电、上拉失效）
 */
uint8_t DS18B20_Reset(void)
{
    uint8_t presence;

    DQ_High();                                          /* 释放总线 */
    DS_Delay_us(2);
    DBG("A idle DQ=%d\r\n", DQ_Read());                 /* 期望 1：上拉正常工作 */

    DQ_Low();                                           /* 拉低，发复位脉冲 */
    DS_Delay_us(500);
    DBG("B low  DQ=%d\r\n", DQ_Read());                 /* 期望 0：主机真的把线拉低了 */

    DQ_High();                                          /* 释放，等从机应答 */
    DS_Delay_us(30);                                    /* 改短到 30us，存在脉冲刚出现的时刻 */
    presence = DQ_Read();
    DBG("C pres DQ=%d\r\n", presence);                  /* 期望 0：从机把线拉低 */

    DS_Delay_us(470);                                   /* 等存在脉冲结束 */
    DBG("D end  DQ=%d\r\n", DQ_Read());                 /* 期望 1：总线恢复空闲 */

    return presence;
}

/* 1-Wire 写一个字节，低位先发 */
void DS18B20_WriteByte(uint8_t data)
{
    uint8_t i;                                  /* 位计数器 */

    for (i = 0; i < 8; i++)                     /* 8 位 */
    {
        if (data & 0x01)                        /* 判断最低位是 0 还是 1 */
        {
            DQ_Low();                           /* 写 1：先拉低 */
            DS_Delay_us(2);                     /* 只保持 2us（协议要求 1~15us） */
            DQ_High();                          /* 立刻释放 */
            DS_Delay_us(60);                    /* 补足时隙到 62us */
        }
        else
        {
            DQ_Low();                           /* 写 0：拉低 */
            DS_Delay_us(60);                    /* 保持 60us 以上（协议要求 60~120us） */
            DQ_High();                          /* 释放 */
            DS_Delay_us(2);                     /* 恢复 2us */
        }
        data >>= 1;                             /* 右移一位，准备下一个 */
    }
}

/* 1-Wire 读一个字节，低位先到 */
uint8_t DS18B20_ReadByte(void)
{
    uint8_t i;                                  /* 位计数器 */
    uint8_t data = 0;                           /* 拼接结果 */

    for (i = 0; i < 8; i++)                     /* 8 位 */
    {
        data >>= 1;                             /* 右移，给新的位腾出最高位 */

        DQ_Low();                               /* 主机拉低，启动读时隙 */
        DS_Delay_us(2);                         /* 保持 2us（至少 1us） */
        DQ_High();                              /* 释放，从机开始驱动数据 */
        DS_Delay_us(10);                        /* 等 10us，数据稳定 */
        if (DQ_Read())                          /* 采样 */
        {
            data |= 0x80;                       /* 读到 1，最高位置 1 */
        }
        DS_Delay_us(50);                        /* 补足时隙到 62us */
    }

    return data;                                /* 返回拼好的字节 */
}

/* 读一次温度，返回原始值（单位 0.0625°C） */
int16_t DS18B20_ReadRaw(void)
{
    DS18B20_StartConvert();                         /* 第一步：启动 */
    HAL_Delay(750);                                 /* 阻塞等够时间 */
    return DS18B20_ReadResult();                    /* 第二步：读取 */
}

/* 只启动转换，不等待，立刻返回 */
void DS18B20_StartConvert(void)
{
    DS18B20_Reset();                                /* 复位总线 */
    DS18B20_WriteByte(0xCC);                        /* 0xCC = 跳过 ROM */
    DS18B20_WriteByte(0x44);                        /* 0x44 = 启动转换，发完就走 */
}

/* 读取转换结果，调用前必须保证已经过了 750ms */
int16_t DS18B20_ReadResult(void)
{
    uint8_t tl;                                     /* 温度低字节 */
    uint8_t th;                                     /* 温度高字节 */

    DS18B20_Reset();                                /* 再次复位 */
    DS18B20_WriteByte(0xCC);                        /* 跳过 ROM */
    DS18B20_WriteByte(0xBE);                        /* 0xBE = 读暂存器 */

    tl = DS18B20_ReadByte();                        /* 低字节先出 */
    th = DS18B20_ReadByte();                        /* 高字节后出 */

    return ((int16_t)th << 8) | tl;                 /* 拼成有符号 16 位 */
}

