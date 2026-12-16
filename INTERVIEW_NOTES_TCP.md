# 第1节 TCP 基础（一）：IP、端口与三次握手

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
