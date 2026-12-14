/*
 * modbus.c
 *
 *  Created on: Dec 10, 2026
 *      Author: tao
 */

#include "modbus.h"                   // 自己的声明
#include "mb_regs.h"                  // 四张寄存器表
#include "uart_ringbuf.h"             // ring_buf / ring_head / ring_tail
#include "debug.h"                    // DBG / DBG_Hex
#include <string.h>                   // memcpy 等
#include "main.h"

extern UART_HandleTypeDef huart2;              /* Modbus 走 USART2，接 MAX485 */

/* ============================================================
 *  CRC16：CRC-16/MODBUS，多项式镜像 0xA001，初值 0xFFFF
 * ============================================================ */
uint16_t CRC16(uint8_t *buf, uint16_t len)   // buf 数据首地址，len 字节数
{
    uint16_t crc = 0xFFFF;            // 标准规定的初值，不能用 0

    for (uint16_t i = 0; i < len; i++)          // 外层：逐字节
    {
        crc ^= buf[i];                          // 把当前字节异或进低 8 位，保留历史信息

        for (uint8_t j = 0; j < 8; j++)         // 内层：一个字节 8 位，每位一轮
        {
            if (crc & 0x0001)                   // 看最低位是不是 1（决定这一步"除不除得动"）
                crc = (crc >> 1) ^ 0xA001;      // 是 1：右移一位，再异或多项式（相当于减去除数）
            else
                crc >>= 1;                      // 是 0：只右移，不做减法
        }
    }
    return crc;                                 // 返回 16 位校验值（发送时要拆成低字节在前）
}

/* ============================================================
 *  从环形缓冲取出一帧
 *  返回：取到的字节数，0 表示当前没有数据
 * ============================================================ */
static uint16_t MB_TakeFrame(uint8_t *out, uint16_t *len)   // out 输出缓冲，len 回传长度
{
    uint16_t h;                                 // 先存一份 head 的快照

    __disable_irq();                            // 关总中断：防止刚好在拷 head 时中断改了它
    h = ring_head;                              // 读当前写指针
    __enable_irq();                             // 立刻开回来，别长时间关中断

    if (h == ring_tail)                         // 头和尾重合 = 缓冲区空
        return 0;                               // 没有新数据，直接返回 0

    uint16_t n = 0;                             // 本次取出的字节计数

    while (ring_tail != h && n < MB_FRAME_MAX)  // 从尾追到头，或取满为止
    {
        out[n++] = ring_buf[ring_tail];         // 搬一个字节到输出缓冲
        ring_tail = (ring_tail + 1) % RX_BUF_SIZE;   // 读指针前进，到 256 就绕回 0
    }

    *len = n;                                   // 把长度回传给调用者
    return n;                                   // 返回值同时也是长度，方便判空
}

static void MB_Send(uint8_t *buf, uint16_t n)   // buf 是"不含 CRC"的帧内容，n 是它的长度
{
    uint16_t crc = CRC16(buf, n);               // 对前面的内容算 CRC

    buf[n++] = crc & 0xFF;                      // 先放低字节（Modbus 规定 CRC 低字节在前）
    buf[n++] = crc >> 8;                        // 再放高字节

    DBG_Hex("TX", buf, n);                      // 调试打印：打印最终整帧（走 USART1，不污染 485）

    /* ---- 第一步：拉高 DE，MAX485 从接收切到发送 ---- */
    HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_SET);

    /* ---- 第二步：阻塞发送整帧，超时 100ms ---- */
    HAL_UART_Transmit(&huart2, buf, n, 100);

    /* ---- 第三步：等 TC，确保最后一个 bit 真的上了总线 ---- */
    /* 只等 TXE 不够：TXE 只说明寄存器空，最后字节还在移位寄存器里 */
    uint32_t t0 = HAL_GetTick();                // 记个时间戳，防止意外死等
    while (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_TC) == RESET)
    {
        if (HAL_GetTick() - t0 > 10)            // 超过 10ms 还没置位，认为异常，强行退出
            break;                              // 不 break 的话卡死在这里，比通信失败更难查
    }

    /* ---- 第四步：拉低 DE，切回接收，把总线让出来 ---- */
    HAL_GPIO_WritePin(RS485_DE_GPIO_Port, RS485_DE_Pin, GPIO_PIN_RESET);
}

/* ============================================================
 *  回复异常响应
 *  func 原功能码，code 异常码（01 非法功能 / 02 非法地址 / 03 非法数据值）
 * ============================================================ */
static void MB_ReplyException(uint8_t func, uint8_t code)
{
    uint8_t resp[5];                            // 异常帧固定 5 字节：地址+功能+异常码+2字节CRC

    resp[0] = MB_SLAVE_ADDR;                    // 从机地址
    resp[1] = func | 0x80;                      // 功能码最高位置 1，表示"这帧是异常"
    resp[2] = code;                             // 具体异常码

    MB_Send(resp, 3);                           // 前 3 字节交给 MB_Send，它负责追加 CRC
}

/* ============================================================
 *  读寄存器通用函数
 *  func  = 0x03 读保持寄存器 / 0x04 读输入寄存器
 *  table = 从哪张表读（mb_holding 或 mb_input）
 * ============================================================ */
static void MB_ReadRegs(uint8_t func, uint16_t *table, uint16_t start, uint16_t count)
{
    uint8_t  resp[MB_FRAME_MAX];                   // 响应帧缓冲
    uint16_t n = 0;                                // 写指针

    if (count < 1 || count > 125)                  // 协议规定一次最多读 125 个
    {
        MB_ReplyException(func, 0x03);             // 回"非法数据值"
        return;                                    // 结束
    }

    if (start + count > MB_REG_NUM)                // 请求范围超出实际拥有的寄存器数
    {
        MB_ReplyException(func, 0x02);             // 回"非法数据地址"
        return;                                    // 结束
    }

    resp[n++] = MB_SLAVE_ADDR;                     // [0] 从机地址
    resp[n++] = func;                              // [1] 功能码原样回（03 就回 03，04 就回 04）
    resp[n++] = (uint8_t)(count * 2);              // [2] 后面数据区字节数

    for (uint16_t i = 0; i < count; i++)           // 逐个寄存器搬
    {
        uint16_t v = table[start + i];             // ← 唯一的变化点：从传入的那张表读
        resp[n++] = v >> 8;                        // 高字节在前
        resp[n++] = v & 0xFF;                      // 低字节在后
    }

    MB_Send(resp, n);                              // 补 CRC 发出
}

/* ============================================================
 *  功能码 0x06：写单个保持寄存器
 *  请求：addr 06 addrHi addrLo valHi valLo crcLo crcHi
 *  响应：把请求原样发回去（共 8 字节）——这是 06 的规矩，不是回数据
 * ============================================================ */
static void MB_WriteSingle(uint16_t addr, uint16_t value)   // addr 目标寄存器，value 要写的值
{
    uint8_t  resp[8];                     // 06 的响应就是 8 字节，跟请求一模一样
    uint16_t n = 0;                       // 写指针

    /* ---- 范围检查：写操作比读更危险，必须先查 ---- */
    if (addr >= MB_REG_NUM)               // 目标地址超出了我实际拥有的寄存器数量
    {
        MB_ReplyException(0x06, 0x02);    // 回"非法数据地址"
        return;                           // 结束，绝不往下走
    }

    /* ---- 真正写入 ---- */
    mb_holding[addr] = value;             // 把值存进寄存器表，下一次读就能读到新值

    /* ---- 组响应：把请求原样回显 ---- */
    resp[n++] = MB_SLAVE_ADDR;            // [0] 地址
    resp[n++] = 0x06;                     // [1] 功能码
    resp[n++] = addr >> 8;                // [2] 地址高字节
    resp[n++] = addr & 0xFF;              // [3] 地址低字节
    resp[n++] = value >> 8;               // [4] 值高字节
    resp[n++] = value & 0xFF;             // [5] 值低字节

    MB_Send(resp, n);                     // 补 CRC 并发出去
}

/* ============================================================
 *  功能码 0x10：写多个保持寄存器
 *  跟其他功能码不同，这个要访问整帧（要读第 6 字节和数据区）
 * ============================================================ */
static void MB_WriteMulti(uint8_t *frame, uint16_t len)   // 直接收整帧和长度
{
    uint8_t  resp[8];                                     // 响应固定 8 字节
    uint16_t n = 0;                                       // 写指针

    uint16_t start   = ((uint16_t)frame[2] << 8) | frame[3];   // 起始地址
    uint16_t count   = ((uint16_t)frame[4] << 8) | frame[5];   // 要写几个寄存器
    uint8_t  byteCnt = frame[6];                                // 后面有多少数据字节

    /* ---- 检查 1：数量范围 ---- */
    if (count < 1 || count > 123)                         // 0x10 一次最多写 123 个
    {
        MB_ReplyException(0x10, 0x03);                    // 回"非法数据值"
        return;
    }

    /* ---- 检查 2：地址范围 ---- */
    if (start + count > MB_REG_NUM)                       // 写的范围超出我的表
    {
        MB_ReplyException(0x10, 0x02);                    // 回"非法数据地址"
        return;
    }

    /* ---- 检查 3：字节数字段必须等于 数量×2 ---- */
    if (byteCnt != count * 2)                             // 主机自己算错了，或者帧被改坏了
    {
        MB_ReplyException(0x10, 0x03);                    // 拒绝，不能盲信
        return;
    }

    /* ---- 检查 4：整帧长度必须自洽 ---- */
    /* 头 7 字节 + 数据 byteCnt 字节 + CRC 2 字节 = 9 + byteCnt */
    if (len != 9 + byteCnt)                               // 长度对不上
    {
        MB_ReplyException(0x10, 0x03);                    // 拒绝，防止后面循环越界读
        return;
    }

    /* ---- 真正写入 ---- */
    for (uint16_t i = 0; i < count; i++)                  // 逐个寄存器写
    {
        uint16_t v = ((uint16_t)frame[7 + i * 2] << 8)    // 第 i 个值的高字节
                   |  frame[8 + i * 2];                   // 第 i 个值的低字节
        mb_holding[start + i] = v;                        // 存进表
    }

    /* ---- 组响应：只回 8 字节头，不回数据 ---- */
    resp[n++] = MB_SLAVE_ADDR;                            // 地址
    resp[n++] = 0x10;                                     // 功能码
    resp[n++] = start >> 8;                               // 起始地址高字节
    resp[n++] = start & 0xFF;                             // 起始地址低字节
    resp[n++] = count >> 8;                               // 数量高字节
    resp[n++] = count & 0xFF;                             // 数量低字节

    MB_Send(resp, n);                                     // 补 CRC 发出
}


/* ============================================================
 *  协议层初始化
 * ============================================================ */
void MB_Init(void)
{
    MB_Regs_Init();                             // 先把四张表准备好
}

/* ============================================================
 *  主循环轮询：取帧 → 过滤 → 校验 → 分发
 *  main 的 while(1) 里不停地调它
 * ============================================================ */
void MB_Poll(void)
{
    uint8_t  frame[MB_FRAME_MAX];               // 存放从环形缓冲取出的一帧原始字节
    uint16_t len = 0;                           // 这一帧的长度

    /* ---------- 1. 取帧 ---------- */
    if (MB_TakeFrame(frame, &len) == 0)         // 缓冲区空，说明还没有新数据
        return;                                 // 直接返回，主循环继续转

    /* ---------- 2. 长度检查 ---------- */
    if (len < 8)                                // Modbus 最短的合法请求就是 8 字节
    {
        DBG("RX %d bytes, too short, drop\r\n", len);   // 打印原因
        return;                                         // 丢弃
    }

    /* ---------- 3. 地址过滤 ---------- */
    if (frame[0] != MB_SLAVE_ADDR)              // 第 0 字节不是我
    {
        /* 不是我的地址 → 装死，不打印也不回话（总线上有别的从机） */
        return;                                 // 静默丢弃，这是 Modbus 的规矩
    }

    /* ---------- 4. CRC 校验 ---------- */
    if (CRC16(frame, len) != 0x0000)            // 整帧含 CRC 再算一遍，结果必须是 0
    {
        DBG("RX addr=%02X func=%02X CRC FAIL\r\n", frame[0], frame[1]);   // 打印出错信息
        return;                                 // 校验失败一律丢帧，绝不回话
    }

    /* ---------- 5. 解析帧头 ---------- */
    uint8_t  func  = frame[1];                              // 功能码
    uint16_t start = ((uint16_t)frame[2] << 8) | frame[3];  // 起始地址，高字节在前
    uint16_t count = ((uint16_t)frame[4] << 8) | frame[5];  // 数量或要写入的值

    DBG("RX addr=%02X func=%02X start=%d count=%d\r\n",     // 打印解析结果，方便核对
        frame[0], func, start, count);

    /* ---------- 6. 功能码分发 ---------- */
    switch (func)
    {
        case 0x03:                                          // 读保持寄存器（可读写区）
            MB_ReadRegs(0x03, mb_holding, start, count);    // 传保持寄存器表
            break;

        case 0x04:                                          // 读输入寄存器（只读区）
            MB_ReadRegs(0x04, mb_input, start, count);      // 传输入寄存器表
            break;

        case 0x06:                                          // 写单个保持寄存器
            MB_WriteSingle(start, count);                   // start=目标地址，count=要写的值
            break;

        case 0x10:                                        // 写多个保持寄存器
            MB_WriteMulti(frame, len);                    // 传整帧，函数内部自己解析
            break;

        default:                                            // 其他都不支持
            MB_ReplyException(func, 0x01);                  // 回"非法功能码"
            break;
    }

}

