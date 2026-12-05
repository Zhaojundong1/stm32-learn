# stm32-learn

嵌入式软件（MCU 应用/驱动方向）学习仓库 —— C 语言工程能力 + 开发环境练习。

## 环境
- Windows + MSYS2 (UCRT64)
- gcc 16.2.0 / Git / mingw32-make (GNU Make 4.4.1)

## 目录内容
| 文件 | 内容 |
|---|---|
| bit_test.c | 位操作宏 |
| bitfield_test.c | 位域 |
| union_test.c | 联合体 |
| endian_test.c | 大小端判断 |
| ringbuf_test.c | 环形缓冲区 |
| struct_align.c | 结构体对齐 |
| pack_test.c | pack(1) 紧凑对齐 |
| sm_test.c | 表驱动状态机 |
| list_test.c / list_practice.c | 单链表 |
| stack_test.c | 数组模拟栈 LIFO |
| pointer_test.c | 指针 swap |
| main.c / math_func.c / math_func.h | 多文件编译链接 |
| Makefile | 模式规则 + 增量编译 |

## 面试速记
见 [INTERVIEW_NOTES.md](./INTERVIEW_NOTES.md)。
