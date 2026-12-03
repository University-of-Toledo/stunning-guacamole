# Lab 16: debounce

physically bounce open and closed several times over a few milliseconds whenever the button is
pressed or released. A program that polls the raw GPIO value on every loop iteration will see 
this as many spurious transitions rather than one clean press, which is why software debouncing 
is required: The code must filter out these transient bounces and report only the stable,
intended state changes. 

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
| GPIO23 (physical pin 16) | push button terminal |
| GPIO17 (physical pin 11) | 330 ohm resistor -> red anode |
| GND (physical pin 9) | common cathode (longest lead) |

Common-anode LED instead? Connect the common lead to **3.3V (pin 1)**, not
GND, and run with `-a` to invert the outputs.

## Build and run

```
sudo apt install libgpiod-dev gpiod valgrind
make
./debounce             # runs a message in morse code until Ctrl+C
make valgrind          # 1 cycle under valgrind, log in valgrind.log
```

If you get "Permission denied" on `/dev/gpiochipN`, add your user to the
`gpio` group (`sudo usermod -aG gpio $USER`, then log out and back in).

## Notes

[Add any wiring notes or issues you ran into here.]
