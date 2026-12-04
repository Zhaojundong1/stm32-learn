#include <stdio.h>
#include <stdint.h>

int main(void)
{
    union {
        uint32_t word;
        uint8_t  byte[4];
    } u;

    u.word = 1;   // 只在最低字节放 0x01，其余为0

    if (u.byte[0] == 1) {
        printf("小端（Little-Endian）：低字节在低地址\n");
    } else {
        printf("大端（Big-Endian）：高字节在低地址\n");
    }

    return 0;
}