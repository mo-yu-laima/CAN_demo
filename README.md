# CAN_test — STM32F103C8T6 CAN 总线通信示例

## 项目简介

基于 STM32F103C8T6 (Blue Pill) 的 CAN 总线通信演示项目。
使用 STM32 HAL 库驱动 CAN1 外设，实现周期发送和轮询接收。

## 硬件接线

| 引脚 | 功能 |
|------|------|
| PA11 | CAN_RX |
| PA12 | CAN_TX |
| PC13 | 板载 LED（低电平点亮） |

需要外接 CAN 收发器（如 TJA1050、SN65HVD230 等）将 CAN TX/RX 转换为差分信号。

## CAN 总线参数

| 参数 | 值 |
|------|-----|
| 波特率 | 600 kbps |
| 时钟源 | APB1 = 36 MHz |
| 预分频器 (Prescaler) | 4 |
| BS1 | 11 TQ |
| BS2 | 3 TQ |
| SJW | 2 TQ |

## Demo 行为

1. **CAN 发送**：每隔 500ms 发送一帧标准数据帧
   - ID = 0x123
   - DLC = 8
   - 第 1 字节为递增计数（0～255 循环）
   - 第 2～8 字节为固定测试数据（0x11～0x77）
   - 发送成功后板载 LED 翻转

2. **CAN 接收**：在主循环中轮询 FIFO0
   - 检测到接收报文时调用 `HAL_CAN_GetRxMessage()` 读取
   - 当前仅作为接收演示，不处理数据
   - 过滤器设置为接收所有 ID

## 编译与烧录

### 环境要求

- ARM GCC 工具链（arm-none-eabi-）
- Make
- ST-Link 工具（或 OpenOCD）

### 编译

```bash
make
```

编译产物为 `Build/CAN_test.elf` / `.hex` / `.bin`。

### 烧录 (ST-Link)

```bash
make flash
```

或使用 OpenOCD：

```bash
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program Build/CAN_test.hex verify reset exit"
```

## 测试方法

1. 将 CAN_H/CAN_L 连接到 USB-CAN 分析仪或另一个 CAN 节点
2. 将所有节点波特率设为 600 kbps
3. 上电后观察：
   - 总线应周期出现 ID=0x123 的 8 字节数据帧
   - 板载 LED 每 500ms 闪烁一次
   - 向本设备发送任意 CAN 帧，程序可通过轮询接收

## 项目结构

```
CAN_test/
├── Core/
│   ├── Inc/           # 头文件
│   │   ├── main.h
│   │   ├── can.h
│   │   └── gpio.h
│   └── Src/           # 源文件
│       ├── main.c     # 主程序 + CAN 通信 Demo
│       ├── can.c      # CAN 初始化配置
│       └── gpio.c     # GPIO 配置
├── Drivers/           # HAL 驱动
├── CAN_test.ioc       # CubeMX 配置文件
├── Makefile           # 编译脚本
├── README.md          # 本文件
└── startup_stm32f103xb.s
```

## 注意事项

- CAN 控制器为 Normal 模式，总线空闲时 TX 引脚为高阻态（由收发器控制）
- 确保 CAN 总线两端各有一个 120Ω 终端电阻
- 当前使用轮询方式接收，如需更高实时性可改为中断方式

## License

本项目基于 STM32Cube FW_F1 框架生成，代码仅供学习参考。
