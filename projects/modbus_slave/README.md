# Modbus RTU 从机 + 多路环境传感器网关

基于 STM32F103C8T6 的 Modbus RTU 从机，通过 RS485 差分总线上报多路传感器数据。

## 功能

- Modbus RTU 从机，支持 03/04/06/10 四个功能码
- CRC16 校验（多项式 0xA001，初值 0xFFFF）
- USART2 + DMA 环形接收 + IDLE 中断断帧
- PB0 控制 MAX485 收发方向，发完等 TC 标志再切回接收
- 软件模拟 I2C（PB6/PB7），驱动 BH1750 光照传感器
- 软件模拟 1-Wire（PA1），驱动 DS18B20 温度传感器
- 1-Wire 延时用 DWT 周期计数器，误差为零
- 温度采集用状态机实现非阻塞，不影响 Modbus 响应

## 寄存器映射

| 地址 | 内容 | 说明 |
|---|---|---|
| 30001 | 光照原始值 | 除以 1.2 得到 lux |
| 30002 | 温度 × 100 | 除以 100 得到摄氏度 |

## 接线

| 外设 | 引脚 |
|---|---|
| Modbus 串口 | USART2：PA2(TX)、PA3(RX) |
| RS485 方向控制 | PB0 |
| 调试串口 | USART1：PA9(TX)、PA10(RX) |
| BH1750 | PB6(SCL)、PB7(SDA) |
| DS18B20 | PA1 |

## 编译

用 STM32CubeIDE 打开 `modbus_slave.ioc`，重新生成代码后编译。

## 测试

Modbus Poll 连接 USB-RS485，115200 8N1，功能码 04，地址 0，数量 2。
