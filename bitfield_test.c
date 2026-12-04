#include <stdio.h>
#include <stdint.h>

typedef struct {
    unsigned int ready   : 1;   // bit0  就绪标志
    unsigned int error   : 1;   // bit1  错误标志
    unsigned int mode    : 3;   // bit2~4 模式，0~7
    unsigned int reserved: 27;  // bit5~31 保留，凑满32位
} DeviceStatus;

int main(void)
{
    DeviceStatus s ={0};

    s.ready = 1;
    s.mode = 5;

    printf("ready  = %u\n", s.ready);
    printf("error  = %u\n", s.error);
    printf("mode   = %u\n", s.mode);

    // 直接读整个原始32位，看位长什么样
    uint32_t raw = *(uint32_t *)&s;
    printf("raw = 0x%08X\n", raw);

    printf("sizeof(DeviceStatus) = %zu 字节\n", sizeof(DeviceStatus));
    return 0;
}