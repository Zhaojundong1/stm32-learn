#include <stdio.h>
#include <stdint.h>

// 四个位操作宏
#define SET_BIT(REG, BIT)    ((REG) |= (BIT))
#define CLR_BIT(REG, BIT)    ((REG) &= ~(BIT))
#define TOGGLE_BIT(REG, BIT) ((REG) ^= (BIT))
#define READ_BIT(REG, BIT)   (((REG) & (BIT)) ? 1 : 0)

// 模拟 GPIOA 的 ODR 寄存器（32位，低16位对应16个引脚）
static uint32_t GPIOA_ODR = 0;

// 定义引脚位：引脚5
#define LED_PIN5  (1 << 5)

void print_odr(void) {
    for (int i = 15; i >= 0; i--) {
        putchar((GPIOA_ODR & (1 << i)) ? '1' : '0');
    }
}

int main(void) {
    printf("初始 ODR: "); print_odr(); printf("  全灭\n");

    SET_BIT(GPIOA_ODR, LED_PIN5);          // 点亮引脚5的灯
    printf("点亮LED5 : "); print_odr(); printf("  第5位应为1\n");

    CLR_BIT(GPIOA_ODR, LED_PIN5);         // 熄灭
    printf("熄灭LED5 : "); print_odr(); printf("  第5位应为0\n");

    TOGGLE_BIT(GPIOA_ODR, LED_PIN5);      // 翻转一次 → 又亮
    printf("翻转一次 : "); print_odr(); printf("  第5位应为1\n");

    printf("读LED5状态: %d\n", READ_BIT(GPIOA_ODR, LED_PIN5));

    return 0;
}
