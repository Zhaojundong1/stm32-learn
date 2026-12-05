# 嵌入式 C 面试速记（第 1 周）

## 1. C 程序从源码到可执行，经过哪几步？
.c → 预处理(-E, 展开#include/宏, .i) → 编译(-S, 翻汇编, .s) → 汇编(-c, 机器码, .o) → 链接(所有.o+库拼成 exe/hex)。
注意：搬.data、清.bss 是上电后启动文件干的事，不在编译链接阶段。

## 2. 编译错 vs 链接错
- 编译错(-c 阶段)：语法错、函数未声明(没include头文件)，出不了 .o。
- 链接错(链接阶段)：声明有了但实现的.o没进来，报 undefined reference to 'xxx'，出不了 exe。
一句话：编译错是"不认识这个名字"，链接错是"认识但找不到实现"。

## 3. #include 头文件做了什么？
只把 .h 里的声明文字粘贴进来，不调用、不链接代码。它只告诉编译器"有这个函数、长什么样"。
真正实现还在 .o 里，光 include 只是有声明，链接时找不到实现的 .o 才报 undefined reference。
记住：include 是贴声明，链接才是接实现。

## 4. size 三列与 Flash/RAM
- text：代码 + 常量(.rodata)，在 Flash。
- data：有初值的变量，初值备份在 Flash，本体在 RAM 可读写。
- bss：无初值变量，上电清零，在 RAM。
Flash 占用 = text + data；RAM 占用 = data + bss。

## 5. MCU 上电第一个函数？main 之前四件事
上电先从 0x08000000 读出 MSP 栈顶值，跳 Reset_Handler，它在 main 之前：
① 把 .data 初值从 Flash 拷到 RAM；② 把 .bss 整块清 0；③ SystemInit 配时钟；④ 跳转 main。
(定 Flash/RAM 地址大小、各段起止是链接脚本 .ld 在链接阶段做的，不是上电后做的。)

## 6. .data 为什么拷到 RAM？.rodata 为什么放 Flash？
.data 是要被修改的变量，Flash 只读写不了，所以本体必须在可读写的 RAM，初值备份在 Flash 上电拷过去。
.rodata 是只读常量，不需要可写，放只读的 Flash 正好，省宝贵的 RAM。
口诀：只读的(代码、常量)住 Flash，要读写的(变量)住 RAM。

## 7. 启动文件 .s 与链接脚本 .ld 怎么配合？
.ld 在链接时定义边界符号、算好各段在 Flash/RAM 的起止：_sdata/_edata/.data 起止，_sbss/_ebss/.bss 起止。
启动文件 .s 上电时拿这些地址：拷 .data、清 .bss。
一句话：.ld 画地图(定地址)，启动文件按地图干活(拷贝、清零)。
