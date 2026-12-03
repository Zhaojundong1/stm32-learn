#include <stdio.h>

#pragma pack(1)
struct S3 {
    char a;
    int  b;
    char c;
};
#pragma pack()

int main(void) {
    printf("sizeof(struct S3) = %zu\n", sizeof(struct S3));
    return 0;
}
