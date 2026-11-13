# Lab 13: Multi-Color LED

Drives a common-cathode RGB LED from three GPIO lines with libgpiod. Each
channel is fully on or off, giving eight colors: off, red, green, blue,
yellow, cyan, magenta, and white.

## Boards

Tested design targets the **Raspberry Pi 4** and **Raspberry Pi 5**.

| Board | GPIO controller label | Device |
| --- | --- | --- |
| Pi 4 | `pinctrl-bcm2711` | `/dev/gpiochip0` |
| Pi 5 | `pinctrl-rp1` | `/dev/gpiochip4` on older kernels, `/dev/gpiochip0` on newer ones |

The program finds the right chip by its label, so the same build works on
both boards. On both, the line offset equals the BCM GPIO number. To force a
chip, pass `-g /dev/gpiochipN` (check with `gpiodetect`).

## libgpiod API version

Check with:

```
pkg-config --modversion libgpiod
make info
```

- **1.x** (Raspberry Pi OS Bookworm): v1 API
  (`gpiod_chip_get_lines`, `gpiod_line_request_bulk_output`,
  `gpiod_line_set_value_bulk`, `gpiod_line_release_bulk`)
- **2.x** (Raspberry Pi OS Trixie): v2 API
  (`gpiod_line_settings`, `gpiod_line_config`, `gpiod_chip_request_lines`,
  `gpiod_line_request_set_values`, `gpiod_line_request_release`)

The Makefile detects the version and defines `GPIOD_API_V2` for 2.x.

API version used for my submission: **[fill in: v1 or v2, and the version number]**

## Wiring

Wire with the Pi **powered off**. RGB LED is common cathode (longest lead).

| Pi signal | Connects to |
| --- | --- |
| GPIO17 (physical pin 11) | 330 ohm resistor -> red anode |
| GPIO27 (physical pin 13) | 330 ohm resistor -> green anode |
| GPIO22 (physical pin 15) | 330 ohm resistor -> blue anode |
| GND (physical pin 9) | common cathode (longest lead) |

Common-anode LED instead? Connect the common lead to **3.3V (pin 1)**, not
GND, and run with `-a` to invert the outputs.

## Build and run

```
sudo apt install libgpiod-dev gpiod valgrind
make
./rgb                  # cycle all colors every 500 ms until Ctrl+C
./rgb -c magenta       # hold one color until Ctrl+C
./rgb -d 250 -n 3      # 3 cycles at 250 ms per color, then exit
./rgb -a               # common-anode LED
make valgrind          # 2 cycles under valgrind, log in valgrind.log
```

If you get "Permission denied" on `/dev/gpiochipN`, add your user to the
`gpio` group (`sudo usermod -aG gpio $USER`, then log out and back in).

## Notes

[Add any wiring notes or issues you ran into here.]
