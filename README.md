# 基于 STM32 的车载半导体制冷箱

成都信息工程大学电子综合设计实验课程项目。使用 **STM32F103C8T6、AHT 温湿度传感器和半导体制冷片（TEC）** 搭建箱内温度闭环。四个按键调整目标温度，OLED 显示目标温度、实测温度和控制输出。

[硬件接线](#硬件接线) · [编译和使用](#编译和使用) · [控制策略](#控制策略) · [项目结构](#项目结构) · [技术栈](#技术栈与求职展示) · [视觉和 ESP32](#视觉和-esp32-扩展设计)

## 系统架构

```mermaid
flowchart LR
    A["AHT20 / AHT30<br/>I²C1 + CRC 校验"] --> B["STM32F103C8T6<br/>温度采集与闭环控制"]
    K["四键调温"] --> B
    B --> D["OLED<br/>Target / ReadT / Out"]
    B -->|"PA8 · TIM1_CH1"| Q["Q1 / P1<br/>制冷片"]
    B -->|"PA1 · TIM2_CH2"| F["Q2 / P3<br/>冷端与热端风扇"]
    Q --> T["箱内温度"]
    T --> A
```

Q1 调节制冷片，Q2 控制两只 12V 风扇。冷端风扇循环箱内空气，热端散热器和风扇向箱外排热。

## 硬件接线

[![车载制冷箱控制板原理图](Docs/images/schematic-overview.png)](Docs/原理图文件.pdf)

| 模块 | 接口或引脚 | 接线与功能 |
| --- | --- | --- |
| 12V 直流输入 | P2 或 DC1 | P2 的 1 脚接正极，2 脚接 GND。板上再生成 5V 和 3.3V |
| 制冷片 | P1 · PA8 · TIM1_CH1 | 1 脚为 +12V，2 脚经 Q1 接地。PWM 频率为 1 kHz |
| 两只 12V 风扇 | P3 · PA1 · TIM2_CH2 | 两只并联，正极接 1 脚，负极接 2 脚。当前固件上电占空比为 100% |
| AHT 温湿度模块 | U6 · PB8/SCL、PB9/SDA | 3.3V，硬件 I²C1，7 位地址 `0x38`。温控使用温度数据 |
| 128×64 OLED | H2 · PB5/SDA、PB6/SCL | 3.3V，软件 I²C |
| K1–K4 | PB12–PB15 | 低电平按键，由 TIM4 定时扫描 |

首次调试可先断开制冷片，验证风扇、测温和按键。带载前按模块铭牌核对电源容量与散热，并检查 Q1 的导通压降和温升。P1、P3 为 12V 负载接口，5V 风扇需使用单独的 5V 电源。

## 编译和使用

### 编译及烧录

```bash
git clone https://github.com/Mind2Real11/CUIT---Electronic-Integrated-Design-Experiment-Course---Vehicle-Refrigerator.git
cd CUIT---Electronic-Integrated-Design-Experiment-Course---Vehicle-Refrigerator/MDK-ARM
```

- **Keil MDK-ARM**：打开 `dianzong.uvprojx`，安装 STM32F1xx Device Family Pack，选择 Arm Compiler 6，构建 `dianzong`。在工程中选择与硬件匹配的 SWD 探针与 Flash 算法，再下载程序。
- **VS Code / CMSIS-Toolbox**：激活 Keil Studio 工具环境，安装 `dianzong.cproject.yml` 声明的 CMSIS Packs。使用 CMSIS Solution 扩展构建 `dianzong.csolution.yml`，或在已配置 Arm Compiler 6、CMake 和 Ninja 的终端执行下面的命令。CMSIS 调试目标配置为 CMSIS-DAP / pyOCD。

```sh
cbuild dianzong.csolution.yml --context dianzong+dianzong
```

CMSIS 构建产物位于 `MDK-ARM/out/dianzong/dianzong/dianzong.axf`。烧录前确认探针的 SWDIO、SWCLK 和 GND 已与 MCU 板连接。

### 上电调温

```text
Target:20.0
ReadT:--
Out:0.0
```

上电默认目标为 **20.0°C**。首次有效采样后，`ReadT` 显示实测温度。`Out` 为带符号的控制输出，`-99.0` 对应制冷片 **99% PWM 占空比**。

| 按键 | 松开后动作 |
| --- | --- |
| K1 | 目标温度 +0.1°C |
| K2 | 目标温度 −0.1°C |
| K3 | 目标温度 +1.0°C |
| K4 | 目标温度 −1.0°C |

测温失败时显示 `ReadT:--`，并关断制冷。再次收到有效温度后恢复计算。可在 [CoolingControl.c](MDK-ARM/usr/CoolingControl.c) 修改 `i32CoolingTargetTenths_` 调整上电默认目标，单位为 0.1°C。

## 控制策略

```mermaid
flowchart TD
    S["测温完成或目标温度变更"] --> V{"读数有效且实际温度高于目标？"}
    V -->|"否"| Z["制冷关闭 / 清积分"]
    V -->|"是"| H{"实际温度高出目标超过 1°C？"}
    H -->|"是"| M["99% PWM / 清积分"]
    H -->|"否"| P["位置式 PID<br/>Kp = 5.0 / Ki = 0.1 / Kd = 0.0"]
    Z --> W["更新 TIM1_CH1"]
    M --> W
    P --> W
```

- **采样调度**：TIM4 每 1 ms 进入中断，调用按键扫描并每 10 ms 设置测温任务标志。主循环处理 I²C 事务，AHT 测量间隔配置为约 500 ms。
- **控制算法**：仅在实际温度高出目标不超过 1°C 时使用 PID。积分按实际采样间隔计算，输出饱和时限制积分继续累积。
- **界面交互**：OLED 随测温和按键事件局部刷新。按键改变目标后，根据最近一次有效温度立即重算输出。

## 项目结构

```text
.
├── Core/                        # CubeMX 生成的底层初始化、I²C 和定时器
├── Drivers/                     # STM32F1 HAL、CMSIS
├── Docs/
│   ├── 原理图文件.pdf            # 控制板完整原理图
│   ├── 90166/                   # AHT 规格书与参考例程
│   └── images/                  # README 原理图预览
├── MDK-ARM/
│   ├── hardware/                # AHT、OLED、按键驱动
│   ├── usr/
│   │   ├── main.c               # 应用入口、按键及 OLED 界面
│   │   ├── CoolingControl.c/.h  # 温控策略、目标温度与制冷 PWM
│   │   └── PID.c/.h             # 位置式 PID、时间步长与积分限幅
│   ├── dianzong.uvprojx          # Keil 工程
│   └── dianzong.csolution.yml    # CMSIS Solution
└── dianzong.ioc                 # STM32CubeMX 配置
```

## 技术栈与求职展示

| 方向 | 技术栈 | 项目中的落点 |
| --- | --- | --- |
| 嵌入式固件 | C99、STM32F103、Cortex-M3、HAL、CMSIS | 外设初始化、主循环和定时中断协作 |
| 传感器与总线 | AHT、I²C、CRC-8、状态机 | 分离触发、等待与读取阶段；校验失败时关断制冷 |
| 闭环与执行 | 位置式 PID、PWM、抗积分饱和、MOSFET 低边驱动 | 两路独立的定时器输出，按温差切换固定占空比和 PID |
| 人机交互 | GPIO 按键、软件 I²C、OLED | 目标以整数形式保存并按 0.1°C 步进，显示按事件局部刷新 |
| 工程工具 | STM32CubeMX、Keil MDK、Arm Compiler 6、CMSIS-Toolbox、SWD、Git | 配置、构建、烧录调试、版本管理 |

**简历项目描述**

> 基于 STM32F103 搭建半导体制冷箱闭环，完成 AHT 测温及 CRC 校验、双路 PWM 驱动、带抗积分饱和的分段温控、四键调温与 OLED 实时显示。通过定时中断调度传感器状态机，在主循环完成 I²C 事务和控制计算，实现无效温度下的制冷关断。

## 视觉和 ESP32 扩展设计

本仓库发布的是 **STM32 温控固件和硬件原理图**。视觉识别、ESP32 固件和跨板协议是扩展设计，当前仓库暂无相应源码、模型和启动命令。

```mermaid
flowchart LR
    C["箱内摄像头"] --> V["独立视觉端<br/>物品检测 / 状态识别"]
    V -.->|"识别结果"| E["ESP32<br/>Wi-Fi 网关"]
    E -.->|"UART 遥测"| S["STM32<br/>本地温控闭环"]
    E -.->|"温度 / 状态"| U["监控端"]
```

- **视觉端**：可用独立 Linux 设备接摄像头，采用 OpenCV 做帧采集和预处理，配合轻量模型做物品检测或状态识别。检测结果用于展示或记录。
- **ESP32 端**：可用 PlatformIO 与 ESP-IDF 或 Arduino-ESP32 开发 UART 和 Wi-Fi 网关，实现温度、占空比及识别状态的上报。接入时需定义 UART 帧格式、串口参数和断连行为。
- **职责边界**：温度控制、按键、PWM 和故障关断由 STM32 本地执行。视觉端或网关断连时，本地温控仍可独立运行。

## 许可

当前仓库暂无项目级许可证。HAL、CMSIS 等第三方组件的许可见其随附文件。
