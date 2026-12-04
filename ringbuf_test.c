#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define RB_SIZE 8   // 数组8格，留1格，实际能存7个

typedef struct {
    uint8_t buf[RB_SIZE];
    uint16_t head;   // 写位置
    uint16_t tail;   // 读位置
} RingBuf;

void rb_init(RingBuf *rb) {
    rb->head = 0;
    rb->tail = 0;
}

bool rb_is_empty(const RingBuf *rb) {
    return rb->head == rb->tail;
}

bool rb_is_full(const RingBuf *rb) {
    return (rb->head + 1) % RB_SIZE == rb->tail;
}

// 写一个字节，成功返回true
bool rb_put(RingBuf *rb, uint8_t data) {
    if (rb_is_full(rb)) return false;
    rb->buf[rb->head] = data;
    rb->head = (rb->head + 1) % RB_SIZE;   // 走到末尾绕回0
    return true;
}

// 读一个字节，成功返回true，结果放out
bool rb_get(RingBuf *rb, uint8_t *out) {
    if (rb_is_empty(rb)) return false;
    *out = rb->buf[rb->tail];
    rb->tail = (rb->tail + 1) % RB_SIZE;
    return true;
}

int main(void) {
    RingBuf rb;
    rb_init(&rb);

    // 生产者：连续写5个
    for (uint8_t i = 'A'; i <= 'E'; i++) {
        if (rb_put(&rb, i))
            printf("写入 %c\n", i);
    }

    // 消费者：读3个
    uint8_t c;
    for (int i = 0; i < 3; i++) {
        if (rb_get(&rb, &c))
            printf("读出 %c\n", c);
    }

    // 再写2个，看绕回
    rb_put(&rb, 'X');
    rb_put(&rb, 'Y');

    // 把剩下的全读完
    printf("--- 剩余全部读出 ---\n");
    while (rb_get(&rb, &c)) {
        printf("读出 %c\n", c);
    }

    printf("读完后是否为空: %s\n", rb_is_empty(&rb) ? "是" : "否");
    return 0;
}