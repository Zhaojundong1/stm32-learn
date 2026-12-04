#include <stdio.h>

struct S1 {
    char a;    // 1 字节
    int  b;    // 4 字节
    char c;    // 1 字节
};

struct S2 {
    char a;
    char c;
    int  b;
};

int main(void) {
    printf("sizeof(struct S1) = %zu\n", sizeof(struct S1));
    printf("sizeof(struct S2) = %zu\n", sizeof(struct S2));
    return 0;
}
