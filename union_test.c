#include <stdio.h>
#include <stdint.h>

// 用途1：寄存器，既能整体读32位，又能按位域拆
typedef union {
    uint32_t raw;                 // 整体32位
    struct {
        uint32_t ready : 1;
        uint32_t error : 1;
        uint32_t mode  : 3;
        uint32_t reserved : 27;
    } bit;
} Reg;

// 用途2：把一个32位数拆成4个字节
typedef union {
    uint32_t word;
    uint8_t  byte[4];
} Split;

int main(void)
{
    // 用途1：整体写，按位读
    Reg r;
    r.raw = 0x00000015;
    printf("ready = %u\n", r.bit.ready);
    printf("mode = %u\n", r.bit.mode);

    // 反过来：按位写，整体看
    r.bit.ready = 1;
    r.bit.mode  = 5;
    printf("raw = 0x%08X\n", r.raw);

    printf("sizeof(Reg) = %zu\n", sizeof(Reg));

    // 用途2：拆字节
    Split s;
    s.word = 0x11223344;
    printf("byte0 = 0x%02X\n", s.byte[0]);
    printf("byte1 = 0x%02X\n", s.byte[1]);
    printf("byte2 = 0x%02X\n", s.byte[2]);
    printf("byte3 = 0x%02X\n", s.byte[3]);

    return 0;
}