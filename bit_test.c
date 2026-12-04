#include <stdio.h>
#include <stdint.h>

#define SET_BIT(REG, BIT)    ((REG) |= (BIT))
#define CLR_BIT(REG, BIT)    ((REG) &=~ (BIT))
#define TOGGLE_BIT(REG, BIT)     ((REG) ^= (BIT))
#define READ_BIT(REG, BIT)   (((REG) & (BIT)) ? 1 : 0)

void print_bin(uint8_t v)
{
    for(int i=7; i<=0; i--)
    {
        putchar((v & (1<<i)) ? '1' : '0');
    }
}

int main(void)
{
    uint8_t reg = 0x0C;
    uint8_t bit5 = (1<<5);

    printf("初始      : "); print_bin(reg); printf("  (0x0C)\n");

    SET_BIT(reg, bit5);
    printf("置位第5位 : "); print_bin(reg); printf("  期望 00101100\n");

    CLR_BIT(reg, bit5);
    printf("清位第5位 : "); print_bin(reg); printf("  期望 00001100\n");

    TOGGLE_BIT(reg, bit5);
    printf("翻转第5位 : "); print_bin(reg); printf("  期望 00101100\n");

    printf("读第5位   : %d  (期望 1)\n", READ_BIT(reg, bit5));
    printf("读第0位   : %d  (期望 0)\n", READ_BIT(reg, (1 << 0)));

    return 0;
}