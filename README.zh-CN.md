# Nulllab Motor Driver Arduino Lib

[English](README.md) | 简体中文

## 概述

**Nulllab Motor Driver Arduino Lib**（`nulllab_motor_driver`）是用于 ESP32 开发板驱动直流电机的 Arduino 库。它基于 ESP32 的 MCPWM 外设，提供两路 PWM 输出，实现电机的正反转与调速。

主要能力：

- **正反转调速**：用带符号占空比（-1023 ~ 1023）控制方向与速度，正数正转、负数反转；
- **资源自动分配**：内部管理 4 个通道，创建多个电机对象即可分别驱动，最多 4 个电机；
- **10 位分辨率 / 75 kHz**：PWM 调节精细、响应快；
- **兼容性强**：同时支持 ESP32 Arduino Core 2.0.17（旧版 MCPWM API）和 3.3.x（新版 API）；
- **使用简单 C++ 库**：包含一个头文件、创建一个对象即可，Arduino IDE 会自动编译源文件。

> 需要 **ESP32 Arduino 内核**（ESP32 / ESP32-S3 等），不支持 AVR 或其它架构。

## 前置条件

- 直流电机及 H 桥驱动模块；
- ESP32 系列开发板。

### 接线

把驱动模块的正极、负极控制引脚接到两个 GPIO，作为构造函数的 `positive_pin`、`negative_pin`。示例中第一个电机（M0）的接法如下：

| 电机驱动信号 | ESP32 开发板    |
| ------------ | ----------------|
| 正极         | GPIO 42         |
| 负极         | GPIO 41         |
| GND          | GND             |
| VCC          | 按驱动模块规格  |

多个电机可同时使用，各自使用独立的 GPIO 对，完整映射如下：

| 电机 | ESP32-S3（正 / 负） | ESP32（正 / 负） |
| ---- | ------------------  | ---------------- |
| M0   | 42 / 41             | 27 / 13          |
| M1   | 1 / 2               | 4 / 2            |
| M2   | 45 / 48             | 17 / 12          |
| M3   | 18 / 21             | 15 / 14          |

## 安装

通过 Arduino 库管理器安装：

1. 打开 Arduino IDE，依次进入 **工具 → 管理库**（Tools → Manage Libraries）；
2. 搜索 `nulllab_motor_driver` 并安装；
3. 选择 ESP32 开发板，如提示则安装 ESP32 Arduino 内核；
4. 在工程中 `#include "nulllab_motor_driver.h"` 即可使用。

本库无外部依赖，仅需 ESP32 Arduino 内核。

## 示例

`examples/ab_motor/ab_motor.ino` 驱动四个电机交替正反转，建议从这里入手。可在 Arduino IDE 中通过 **文件 → 示例 → nulllab_motor_driver → ab_motor** 打开，或直接查看源码：[examples/ab_motor/ab_motor.ino](examples/ab_motor/ab_motor.ino)。

### 工作流程

- `setup()` 以 115200 bps 启动串口，打印 ESP32 Arduino 内核版本，然后对四个 `Motor` 对象分别调用 `Init()`；
- `loop()` 先让四个电机正转 1 秒，再反转 1 秒，循环往复。

### 预期串口输出（115200 bps）

```text
setting up
ESP_ARDUINO_VERSION: 2.0.17
setup completed
forward
backward
forward
backward
...
```

> 版本号取决于你安装的 ESP32 Arduino 内核版本，输出格式来自示例中的 `printf`。

## 配置与 API

### 构造函数

```cpp
nulllab::Motor motor(positive_pin, negative_pin);
```

| 参数 | 说明 |
| :--- | :--- |
| `positive_pin` | 连接驱动模块正极控制端的 GPIO |
| `negative_pin` | 连接驱动模块负极控制端的 GPIO |

### 控制方式

PWM 频率为 75 kHz、分辨率 10 位，占空比取值 -1023 ~ 1023。正值输出到正极一路、负值输出到负极一路，0 表示两路都输出 0（滑行停止）。`RunPwmDuty()` 在对象未初始化时不会驱动硬件。

### API

| 方法 | 说明 |
| :--- | :--- |
| `Motor(positive_pin, negative_pin)` | 构造函数，参数见上表 |
| `bool Init()` | 初始化 MCPWM，成功返回 `true` |
| `bool DelInit()` | 释放资源，之后可再次 `Init()` |
| `void RunPwmDuty(int16_t duty)` | 设置占空比：-1023 ~ 1023，正数为正转 |
| `int16_t PwmDuty() const` | 获取当前占空比 |
| `void Stop()` | 占空比置 0（滑行停止，非主动制动） |

完整 API 参考见头文件：[src/nulllab_motor_driver.h](src/nulllab_motor_driver.h)。

## 故障排查

**Q：电机不转？**
检查引脚接线、`Init()` 是否调用且返回 `true`、驱动模块是否供电并共地。

**Q：正反转方向反了？**
交换构造函数中 `positive_pin` 和 `negative_pin` 的顺序。

**Q：调速没有变化？**
确认 `RunPwmDuty()` 的参数在 -1023 ~ 1023 范围内，且电机已 `Init()`。

**Q：调用 `Stop()` 后电机还在慢慢转？**
`Stop()` 是滑行停止（两路输出 0），电机靠惯性减速，属于正常现象；若需主动制动，需另加 H 桥短路制动逻辑。

**Q：第 5 个电机 `Init()` 返回 `false`？**
本库最多管理 4 个电机通道，超出后无法分配资源。

**Q：编译报 MCPWM / `driver/mcpwm_prelude.h` 相关错误？**
本库需要 ESP32 Arduino 内核，请选择 ESP32 系列开发板；2.0.x 与 3.x 使用不同的 MCPWM API，库已自动适配。

**Q：串口监视器没有输出？**
示例使用 115200 bps 波特率，请确保串口监视器设置一致。

## 许可证

本项目基于 [MIT License](LICENSE) 发布。
