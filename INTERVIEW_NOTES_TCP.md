# 第39节 TCP 基础（一）：IP、端口与三次握手

## 一、为什么需要 TCP

- 串口是一根线、点对点，收到的就是一串字节
- 网络会丢包、乱序、重复，TCP 在不可靠的网络上做出可靠、有序的字节流

## 二、四个基本概念

- IP 地址：设备在网络里的门牌号，同一局域网不能重复
- 端口号：设备上的房门，502 给 Modbus TCP，5000 留给固件升级
- 客户端 / 服务器：服务器在端口上监听等连接，客户端主动连
- 我们的角色：电脑上的 Modbus Poll 是客户端，F407 网关是服务器
- socket：网络句柄，类似串口句柄 huart2；W5500 内部有 8 个硬件 socket

## 三、TCP 和串口 / RTU 的区别

- 串口点对点、没有连接的概念；TCP 要先三次握手建立连接
- TCP 保证可靠有序，但不保证帧边界：会粘包、会拆包
- RTU 靠 3.5 字符静默时间分帧，帧尾带 CRC16
- Modbus TCP 靠 MBAP 的 Length 字段分帧，不要 CRC

## 四、Modbus TCP 的 MBAP 头（7 字节）

- 事务 ID 2 字节：客户端递增，服务器原样带回，用来对单号
- 协议 ID 2 字节：固定 0x0000，表示 Modbus 协议
- 长度 2 字节：后面还有多少字节，即 Unit ID + PDU 的总长
- Unit ID 1 字节：就是从机地址，0x02 板 B、0x03 板 A、0xF0 网关诊断区
- MBAP 后面跟 PDU：功能码 + 数据

## 五、三次握手与四次挥手

- 客户端发 SYN（seq=x）
- 服务器回 SYN+ACK（seq=y，ack=x+1）
- 客户端回 ACK（ack=y+1），连接建立
- 为什么三次：两次的话服务器不知道客户端收到自己的 SYN
- seq 给每个字节编号，ack 确认收到，丢包重传、乱序重排、重复丢弃
- 断开：FIN → ACK → FIN → ACK，双方各自关自己的方向
- W5500 硬件自动完成握手，代码里只看到 socket 状态变成已连接

## 六、粘包与拆包

- TCP 是字节流，没有一条消息的概念
- 连发两条 12 字节请求，一次 recv 可能收到 24 字节，叫粘包
- 一条 12 字节可能先到 7 字节再到 5 字节，叫拆包
- 解决：按 MBAP 的 Length 定帧
- 先收 6 字节，读出 Length=N，凑够 6+N 字节算一帧
- 多出来的字节留给下一帧，循环处理
- 例：Length=0x0006，整帧 = 6 + 6 = 12 字节

## 七、一次完整的转换实例（读 0x02 的 4 个保持寄存器）

- Poll 发来的 TCP 帧：00 01 00 00 00 06 02 03 00 00 00 04
- 事务 ID 0001、协议 ID 0000、长度 0006、Unit ID 02、功能 03、起始 0000、数量 0004
- 拆掉 MBAP，取 Unit ID 02 和 PDU，加 CRC16（44 3A，低字节先发）
- 发给 RS485 的 RTU 帧（8 字节）：02 03 00 00 00 04 44 3A
- 板 B 回 RTU 帧（13 字节）：02 03 08 00 FA 01 2C 04 D2 16 2E 7F FE
- 字段：地址 02、功能 03、字节数 08、250 300 1234 5678、CRC 7F FE
- F407 去掉地址和 CRC，装回 MBAP：00 01 00 00 00 0B 02 03 08 00 FA 01 2C 04 D2 16 2E
- Length=0x000B=11，即 Unit ID 1 字节 + PDU 10 字节
- 事务 ID 00 01 必须和原请求一致，客户端才认这个应答

## 八、为什么 TCP 不要 CRC 而 RTU 要

- TCP 自带校验、确认、重传，所以 Modbus TCP 帧里没有 CRC
- RS485 物理层不可靠，RTU 帧尾必须带 CRC16
- 网关干的事：拆网络快递盒 → 换成 串口格式（地址+功能+数据+CRC）→ 回包再装回盒子

**1）请求里 Length 为什么是 6**
Length 只数 “Length 字段自己后面” 的字节：Unit ID 1 字节 + PDU 5 字节。读保持寄存器的 PDU = `03 00 00 00 04`，共 5 字节（功能码 1 + 起始地址 2 + 数量 2）。所以 1 + 5 = 6，写成 `00 06`。

**2）请求里为什么是 1 + 10**
应答的 PDU 是 `03 08 00 FA 01 2C 04 D2 16 2E`，共 10 字节：

- 功能码 `03`：1 字节
- 字节数 `08`：1 字节（4 个寄存器 = 8 字节数据）
- 数据 `00 FA 01 2C 04 D2 16 2E`：8 字节

所以 Length = Unit ID 1 + PDU 10 = 11 = `0x000B`。

# 第40节 TCP 基础（二）：socket 状态与 W5500 编程流程

## 一、服务器端的四个关键状态

- CLOSED：连接没开
- LISTEN：已监听，等客户端来连
- ESTABLISHED：三次握手完成，可以收发
- CLOSE_WAIT：对方发了 FIN（芯片自动回 ACK），等我们主动关

## 二、状态怎么流转

- CLOSED → 调 OPEN → INIT
- INIT → 调 LISTEN → LISTEN
- 客户端来握手（芯片自动完成）→ ESTABLISHED
- 对方关闭（芯片自动回 ACK）→ CLOSE_WAIT
- 我们调 DISCONNECT → CLOSED，再重新 OPEN + LISTEN
- 我们主动断开：ESTABLISHED → FIN_WAIT → TIME_WAIT → CLOSED

## 三、W5500 是什么

- 硬件 TCP/IP 协议栈芯片，带 MAC 和 PHY，SPI 接单片机
- 内部 8 个独立 socket（0~7）
- 32KB 收发缓冲，每个 socket 默认收发各 2KB，可调
- 三次握手、ACK、重传、窗口都由芯片自动完成

## 四、常用寄存器与命令

- Sn_MR：socket 模式，TCP 选 TCP
- Sn_PORT：本机端口，Modbus TCP 用 502
- Sn_CR：命令，OPEN / LISTEN / DISCONNECT / CLOSE / SEND / RECV
- Sn_SR：socket 状态
- Sn_RX_RSR：接收缓冲区里还没有读的字节数
- Sn_TX_FSR：发送缓冲区还剩多少空位
- Sn_IR：中断标志，SEND_OK、RECV、CON、TIMEOUT 等

## 五、W5500 做 TCP 服务器的流程

- 复位，读版本号确认 SPI 正常
- 写 MAC、IP、子网掩码、网关
- 选一个 socket：Sn_MR = TCP，Sn_PORT = 502
- 发 OPEN，等 Sn_SR = INIT
- 发 LISTEN，等 Sn_SR = LISTEN
- 等 Sn_SR = ESTABLISHED（客户端点连接，三次握手由芯片完成）
- Sn_RX_RSR > 0 时读数据，读完发 RECV 命令
- 发包：等 Sn_TX_FSR 够，写数据，发 SEND，等 SEND_OK
- Sn_SR = CLOSE_WAIT 时发 DISCONNECT，回 CLOSED 后重新 OPEN + LISTEN

## 六、收发的细节

- 读数据：先从 Sn_RX_RSR 取长度，再从 RX 缓冲区读，读完必须发 RECV 释放空间
- 发数据：先看 Sn_TX_FSR 够不够，不够就等
- 一个 socket 同时只能连一个客户端，想多客户端就多开 socket
- W5500 没有 accept()，连接建立后同一个 socket 直接变 ESTABLISHED

## 七、对应到 F407 的 TcpTask

- 上电初始化 W5500，socket 0 监听 502
- LISTEN 状态等 ESTABLISHED
- ESTABLISHED 状态：收字节，按 MBAP 的 Length 拆帧
- 解析 Unit ID 和 PDU，投给 GateTask 的队列
- 拿到 GateTask 的应答，装回 MBAP，原事务 ID 发回
- CLOSE_WAIT 状态：DISCONNECT，重新 LISTEN 接下一个客户端

## 八、易错点

- 读完数据忘了发 RECV，下次就收不到新数据
- 没看 Sn_TX_FSR 就发，数据会被截断
- 掉线进了 CLOSE_WAIT 不处理，下一个客户端连不进来
- 事务 ID 没有原样带回去，Modbus Poll 会报超时或错配

# 第41节 TCP 基础（三）：W5500 接线与初始化寄存器

## 一、接线（天空星 SPI1）

- 供电：模块 5V 接天空星 5V，GND 接 GND，模块板载稳压降 3.3V
- 5V 和 3.3V 不要同时接，二选一
- SCLK 接 PA5，MISO 接 PA6，MOSI 接 PA7
- SCS 接 PA4，普通 GPIO 输出，低电平有效
- RST 接 PB0 或任一空闲 GPIO
- INT 不接，用轮询
- W5500 支持 SPI Mode 0 和 Mode 3，先用 Mode 0 低速调通

## 二、网络地址规划（USB 网卡直连）

- 电脑 USB 网卡：静态 IP 192.168.1.100，子网掩码 255.255.255.0
- W5500：IP 192.168.1.50，子网掩码 255.255.255.0，网关 192.168.1.1
- 两者必须同一网段
- Modbus Poll 的 TCP 模式连 192.168.1.50:502

## 三、初始化要写的公共寄存器

- VERSIONR（0x0039）：读出来应为 0x04，表示 SPI 通了
- SHAR（6 字节）：MAC 地址，用模块背面的；没有就自己定本地管理地址 02 00 00 12 34 56
- SIPR（4 字节）：本机 IP 192.168.1.50
- SUBR（4 字节）：子网掩码 255.255.255.0
- GAR（4 字节）：网关 192.168.1.1
- RTR（2 字节）：重传等待，0x07D0 = 200ms
- RCR（1 字节）：重传次数，写 0x08

## 四、初始化顺序

- RST 拉低 5ms 再拉高，等 100ms
- 读 VERSIONR，确认 0x04
- 写 SHAR、SIPR、SUBR、GAR
- 写 RTR、RCR
- 清中断标志 Sn_IR = 0xFF
- socket 0：Sn_MR = TCP，Sn_PORT = 502，发 OPEN
- 等 Sn_SR = INIT，发 LISTEN，等 Sn_SR = LISTEN
- 读 PHYCFGR（0x002E）的 LNK 位，1 表示网线链路通

## 五、三个验证点

- VERSIONR = 0x04：SPI 通了
- PHYCFGR 的 LNK = 1：网线通了
- Modbus Poll 能连 192.168.1.50:502：TCP 通了

## 六、易错点

- 5V 和 3.3V 同时接可能烧模块
- SCS 没控制好，SPI 读出来全是 0xFF 或 0x00
- 板子和电脑不在同一网段，怎么都连不上
- IP 写成 0.0.0.0 或和电脑重复
- 换了引脚但代码里 SPI1 的引脚没改，肯定不通

# 第42节 TCP 基础（四）：W5500 的 SPI 帧与寄存器读写

## 一、SPI 一帧的格式（变长模式）

- SCS 拉低开始一帧，拉高结束
- 第 1 字节控制段：BSB[4:0]（位 7~3）+ RWB（位 2，0=读 1=写）+ OM[1:0]（00=变长模式）
- 第 2~3 字节地址段：16 位偏移地址，高字节在前
- 第 4 字节起数据段：读时主机发 0xFF 换回数据，写时发数据
- 控制字节 = (BSB << 3) | (RWB << 2)，读 = (BSB<<3)，写 = (BSB<<3)|0x04

## 二、BSB 块号

- 0x00：公共寄存器
- socket n 寄存器 = 4n+1，TX 缓冲 = 4n+2，RX 缓冲 = 4n+3
- socket 0：0x01 / 0x02 / 0x03
- socket 1：0x05 / 0x06 / 0x07

## 三、公共寄存器地址（偏移）

- MR 0x0000
- GAR 0x0001，4 字节
- SUBR 0x0005，4 字节
- SHAR 0x0009，6 字节
- SIPR 0x000F，4 字节
- RTR 0x0019，2 字节
- RCR 0x001B，1 字节
- PHYCFGR 0x002E
- VERSIONR 0x0039，读出应为 0x04

## 四、Socket 0 常用寄存器偏移

- Sn_MR 0x0000，Sn_CR 0x0001，Sn_IR 0x0002，Sn_SR 0x0003
- Sn_PORT 0x0004，2 字节，高字节在前（502 = 01 F4）
- Sn_TX_FSR 0x0020，2 字节
- Sn_TX_RD 0x0022，Sn_TX_WR 0x0024，各 2 字节
- Sn_RX_RSR 0x0026，2 字节
- Sn_RX_RD 0x0028，Sn_RX_WR 0x002A，各 2 字节

## 五、四个读写函数

- W5500_Read8：发控制+地址，再发 0xFF 收 1 字节
- W5500_Write8：控制+地址+数据 一次发
- W5500_ReadBuf / W5500_WriteBuf：同一帧里连续读写多字节
- 整帧期间 CS 一直低，发完才拉高

## 六、第一个测试

- 读 VERSIONR（BSB=0，地址 0x0039）应为 0x04，说明 SPI 通了
- 写 SIPR 用 WriteBuf(0, 0x000F, ip, 4)

## 七、易错点

- RWB 记反：0 是读，1 是写
- BSB 算错：socket 0 的寄存器块是 1 不是 0
- 地址没按高字节先发
- 一帧中途把 CS 拉高
- 写 Sn_CR 后芯片会自动清零，不用手动清

# 第43节 TCP 基础（五）：W5500 初始化函数与链路检查

## 一、初始化顺序

- 硬件复位：RST 拉低 10ms 再拉高，等 100ms
- 软件复位：MR(0x0000) 写 0x80，轮询等这一位自己清 0
- 读 VERSIONR(0x0039) 应为 0x04，不对就直接返回错误
- 写 SHAR(0x0009) SIPR(0x000F) SUBR(0x0005) GAR(0x0001)
- 写 RTR(0x0019~0x001A)=0x07D0，RCR(0x001B)=0x08
- 清中断：IR(0x0015)、Sn_IR(0x0002) 写 0xFF
- socket0：Sn_MR=0x01(TCP)，Sn_PORT 写 0x01、0xF4（502）
- Sn_CR=0x01(OPEN)，等 Sn_SR=0x13(INIT)
- Sn_CR=0x02(LISTEN)，等 Sn_SR=0x14(LISTEN)

## 二、两个等待

- 等状态：循环读 Sn_SR 到目标值，带超时
- 等软复位：循环读 MR 的 bit7 直到是 0

## 三、PHY 链路检查

- PHYCFGR(0x002E) 的 bit0 就是 LNK
- 1 网线通，0 没通；网线没插时初始化也能成功，插上后 LNK 自动变 1

## 四、返回值约定

- 0 成功
- 1 版本号不是 0x04：查 SPI 接线、供电、CS
- 2 等 INIT 超时：OPEN 没成功
- 3 等 LISTEN 超时

## 五、易错点

- RST 脚没接好或一直是低，读出来全 0xFF
- CS 初始化后忘了先拉高
- 软复位后没等 MR bit7 清零就去写寄存器
- Sn_PORT 的高低字节写反
- Sn_CR 写完芯片自动清零，不用手动清
