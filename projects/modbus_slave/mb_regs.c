/*
 * mb_regs.c
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#include "mb_regs.h"                  // 自己的声明

/* 这四行是"定义"，真正分配内存。头文件里的是 extern 声明，只告诉编译器"有这么个东西" */
uint16_t mb_holding[MB_REG_NUM];      // 保持寄存器数据区
uint16_t mb_input[MB_REG_NUM];        // 输入寄存器数据区
uint8_t  mb_coils[MB_REG_NUM];        // 线圈数据区
uint8_t  mb_discrete[MB_REG_NUM];     // 离散输入数据区

/* ---------- 上电初始化 ---------- */
void MB_Regs_Init(void)
{
    for (uint16_t i = 0; i < MB_REG_NUM; i++)   // 遍历每一张表的每一个位置
    {
        mb_holding[i]  = 0;                     // 保持寄存器清零
        mb_input[i]    = 0;                     // 输入寄存器清零
        mb_coils[i]    = 0;                     // 线圈清零
        mb_discrete[i] = 0;                     // 离散输入清零
    }

    /* 下面填测试数据，让主机读的时候能看到明显的数字，方便核对 */
    mb_holding[0] = 250;                // 40001 = 250，准备对应"温度 25.0℃"
    mb_holding[1] = 300;                // 40002 = 300，准备对应"湿度 30.0%"
    mb_holding[2] = 1234;               // 40003 = 1234，随便一个数，验证多字节拆分
    mb_holding[3] = 5678;               // 40004 = 5678，验证第二个多字节数

    mb_input[0] = 1024;                 // 30001 = 1024，模拟一路 ADC 原始值
    mb_input[1] = 2048;                 // 30002 = 2048，模拟第二路 ADC 原始值

    mb_coils[0] = 1;                    // 00001 = 1，模拟一个继电器处于打开状态
}

