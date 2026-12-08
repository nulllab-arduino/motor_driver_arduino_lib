# Nulllab Motor Driver Arduino Lib

English | [简体中文](README.zh-CN.md)

## Overview

**Nulllab Motor Driver Arduino Lib** (`nulllab_motor_driver`) is an Arduino library for driving DC motors with ESP32 boards. Built on the ESP32's MCPWM peripheral, it provides two PWM outputs for forward/reverse control and speed regulation.

Key features:

- **Forward/reverse speed control**: uses a signed duty cycle (-1023 to 1023) for direction and speed — positive for forward, negative for reverse;
- **Automatic resource allocation**: manages 4 channels internally; create multiple `Motor` objects to drive them independently, up to 4 motors;
- **10-bit resolution / 75 kHz**: fine-grained PWM adjustment with fast response;
- **Broad compatibility**: supports both ESP32 Arduino Core 2.0.17 (legacy MCPWM API) and 3.3.x (new API);
- **Simple C++ library**: just include one header and create one object — Arduino IDE compiles the source files automatically.

Requires the **ESP32 Arduino core** (ESP32 / ESP32-S3, etc.). AVR and other architectures are not supported.

## Prerequisites

- A DC motor and an H-bridge driver module;
- An ESP32 series development board.

### Wiring

Connect the driver module's positive and negative control pins to two GPIOs, passed as `positive_pin` and `negative_pin` to the constructor. The wiring for the first motor (M0) in the example is as follows:

| Motor driver signal | ESP32 board     |
| ------------------- | --------------- |
| Positive            | GPIO 42         |
| Negative            | GPIO 41         |
| GND                 | GND             |
| VCC                 | Per driver spec |

Multiple motors can be used at the same time, each with its own GPIO pair. The complete mapping is:

| Motor | ESP32-S3 (pos / neg) | ESP32 (pos / neg) |
| ----- | -------------------- | ----------------- |
| M0    | 42 / 41              | 27 / 13           |
| M1    | 1 / 2                | 4 / 2             |
| M2    | 45 / 48              | 17 / 12           |
| M3    | 18 / 21              | 15 / 14           |

## Installation

Install via the Arduino Library Manager:

1. Open Arduino IDE and go to **Tools → Manage Libraries**;
2. Search for `nulllab_motor_driver` and install it;
3. Select an ESP32 board; install the ESP32 Arduino core if prompted;
4. Include `"nulllab_motor_driver.h"` in your sketch to use it.

This library has no external dependencies; only the ESP32 Arduino core is required.

## Example

`examples/ab_motor/ab_motor.ino` drives four motors alternating forward and reverse — a good place to start. Open it in Arduino IDE via **File → Examples → nulllab_motor_driver → ab_motor**, or view the source directly: [examples/ab_motor/ab_motor.ino](examples/ab_motor/ab_motor.ino).

### Workflow

- `setup()` starts the serial port at 115200 bps, prints the ESP32 Arduino core version, then calls `Init()` on each of the four `Motor` objects;
- `loop()` drives all four motors forward for 1 second, then reverse for 1 second, repeating.

### Expected serial output (115200 bps)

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

The version depends on the installed ESP32 Arduino core; the output format comes from printf in the example.

## Configuration and API

### Constructor

```cpp
nulllab::Motor motor(positive_pin, negative_pin);
```

| Parameter      | Description                                            |
| -------------- | ------------------------------------------------------ |
| `positive_pin` | GPIO connected to the driver's positive control input  |
| `negative_pin` | GPIO connected to the driver's negative control input  |

### Control behavior

The PWM frequency is 75 kHz with 10-bit resolution, and the duty cycle ranges from -1023 to 1023. Positive values drive the positive channel, negative values drive the negative channel, and 0 sets both channels to 0 (coast stop). `RunPwmDuty()` does not drive the hardware when the object is not initialized.

### API

| Method                             | Description                                          |
| ---------------------------------- | ---------------------------------------------------- |
| `Motor(positive_pin, negative_pin)`| Constructor; see the table above                     |
| `bool Init()`                      | Initialize MCPWM; returns `true` on success          |
| `bool DelInit()`                   | Release resources; `Init()` can be called again      |
| `void RunPwmDuty(int16_t duty)`    | Set duty cycle: -1023 to 1023, positive = forward    |
| `int16_t PwmDuty() const`          | Get the current duty cycle                           |
| `void Stop()`                      | Set duty to 0 (coast stop, not active braking)       |

See the header file for the full API reference: [src/nulllab_motor_driver.h](src/nulllab_motor_driver.h).

## Troubleshooting

**Q: The motor doesn't spin?**
Check the pin wiring, whether `Init()` was called and returned `true`, and whether the driver module is powered and shares a common ground.

**Q: Forward/reverse direction is swapped?**
Swap the order of `positive_pin` and `negative_pin` in the constructor.

**Q: Speed doesn't change?**
Make sure the `RunPwmDuty()` argument is within -1023 to 1023 and the motor has been `Init()`'d.

**Q: The motor still slowly spins after calling `Stop()`?**
`Stop()` is a coast stop (both outputs 0), so the motor slows down by inertia — this is normal. For active braking, add H-bridge short-circuit braking logic.

**Q: The 5th motor's `Init()` returns `false`?**
This library manages at most 4 motor channels; beyond that no resources can be allocated.

**Q: Compile errors about MCPWM / `driver/mcpwm_prelude.h`?**
This library requires the ESP32 Arduino core — select an ESP32 series board. 2.0.x and 3.x use different MCPWM APIs, which the library adapts to automatically.

**Q: No output in the serial monitor?**
The example uses 115200 bps; make sure the serial monitor uses the same baud rate.

## License

This project is released under the [MIT License](LICENSE).
