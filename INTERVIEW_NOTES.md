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

## 8. PWM 输出：频率谁定、占空比谁定？PWM mode1/mode2 区别？

**Q：PWM 的频率和占空比分别由哪些寄存器决定？**

频率由 PSC（预分频）和 ARR（自动重装载）共同决定：

f_PWM = TIM_CLK / [(PSC+1) × (ARR+1)]

以 72MHz、PSC=71、ARR=999 为例：
f = 72000000 / (72 × 1000) = 1kHz。

占空比由 CCR（比较寄存器）决定：
占空比 = CCR / (ARR+1)。

记忆分工：ARR 定一个周期多长（频率），CCR 定高电平占多长（占空比）。

**易错点：分母是 ARR+1，不是 ARR。** 计数器从 0 数到 ARR，一共 ARR+1 个数。
例：PSC=71 不变，要把 1kHz 改成 500Hz：
ARR+1 = 72000000 / (72×500) = 2000 → ARR=1999（不是 499）。

**Q：PWM mode1 和 mode2 有什么区别？（向上计数）**

- mode1：CNT < CCR 输出高电平（有效），CNT ≥ CCR 输出低电平。
- mode2：条件相反，CNT < CCR 输出低电平，CNT ≥ CCR 输出高电平。

同一 CCR 下两者占空比互补：mode2 占空比 = (ARR+1−CCR)/(ARR+1)。
所以 CCR 从小到大变化时，mode1 渐亮、mode2 渐暗，呼吸方向反过来。

**Q：LED 调光为什么用 1kHz 而不是 1Hz？**

频率太低（如 1Hz）人眼能直接看到一秒亮一秒灭的闪烁，不叫调光。
频率高到人眼察觉不出闪烁（一般几十 Hz 以上），眼睛只感受到平均亮度，
调占空比才等于平滑调亮度。LED 调光常用 1~10kHz，再高增加开关损耗和 EMI。

**Q：为什么必须调 HAL_TIM_PWM_Start？**

CubeMX 只完成寄存器配置，不打开输出。Start 才使能 CCxE、启动计数器，
漏了这句引脚没有任何波形，是新手高频坑。
