#include <stdio.h>
#include <stdbool.h>

#define STACK_SIZE 100

int stack[STACK_SIZE];
int top = 0;   // 下一个可压入的位置，也是当前元素个数

// 压栈：把 v 放到栈顶
void push(int v) {
    if (top >= STACK_SIZE) {
        printf("栈满，无法压入 %d\n", v);
        return;
    }
    stack[top] = v;
    top++;
}

// 弹栈：取出栈顶，后进先出
int pop(void) {
    top--;              // 先往下退一格，指向最上面那个
    return stack[top];
}

bool is_empty(void) {
    return top == 0;
}

int main(void) {
    push(10);
    push(20);
    push(30);

    printf("依次弹栈（后进先出）：\n");
    while (!is_empty()) {
        printf("  弹出 %d\n", pop());
    }
    return 0;
}
