# Lab 13: Multi-Color LED

Drives a common-cathode RGB LED from three GPIO lines with libgpiod. Each
channel is fully on or off, giving eight colors: off, red, green, blue,
yellow, cyan, magenta, and white.

## Boards

Tested on **Raspberry Pi 5** (also supports Raspberry Pi 4).

| Board | GPIO controller label | Device |
| --- | --- | --- |
| Pi 4 | `pinctrl-bcm2711` | `/dev/gpiochip0` |
| Pi 5 | `pinctrl-rp1` | `/dev/gpiochip4` on older kernels, `/dev/gpiochip0` on newer ones |

The program auto-detects `/dev/gpiochip0` (`pinctrl-rp1`) on Raspberry Pi 5 by scanning `/dev/gpiochipN` labels.

## libgpiod API version

API version used for my submission: **v2 (2.x)** on **Raspberry Pi 5** using **`/dev/gpiochip0` (`pinctrl-rp1`)**.

## Wiring

- **GPIO17 (physical pin 11)** -> `330 ohm resistor` -> red anode
- **GPIO27 (physical pin 13)** -> `330 ohm resistor` -> green anode
- **GPIO22 (physical pin 15)** -> `330 ohm resistor` -> blue anode
- **GND (physical pin 9)** -> common cathode (longest lead)

## Build and run

```bash
make info
make
./rgb -n 2 -d 200
make valgrind
```
