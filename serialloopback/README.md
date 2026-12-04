# Lab 20: Serial loopback

Demonstrates that a serial port is configured entirely through the
termios API: the c_iflag, c_oflag, c_cflag, and c_lflag fields of a struct termios control
input processing, output processing, hardware-level settings like baud rate and character size,
and line-discipline behavior.

/dev/serial0
lrwxrwxrwx 1 root root 5 Dec  4 12:08 /dev/serial0 -> ttyS0

○ serial-getty@serial0.service - Serial Getty on serial0
     Loaded: loaded (/usr/lib/systemd/system/serial-getty@.service; disabled; preset: enabled)
     Active: inactive (dead)
       Docs: man:agetty(8)
             man:systemd-getty-generator(8)
             https://0pointer.de/blog/projects/serial-console.html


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
| GPIO14 (physical pin 08) | direct to GPIO15 (physical pin 10) |



## Build and run

```
sudo apt install libgpiod-dev gpiod valgrind
make
./serialloopback       # runs the program with multiple baud rates 
			 or message sizes and reports a clear pass/fail
			 summary for each.
make valgrind          # 1 cycle under valgrind, log in valgrind.log
```

If you get "Permission denied" on `/dev/gpiochipN`, add your user to the
`gpio` group (`sudo usermod -aG gpio $USER`, then log out and back in).

## Notes
 Test Results 04/12/2026
[Test 1/6] Baud rate: 9600    | Message size: 16    bytes -> PASS
[Test 2/6] Baud rate: 9600    | Message size: 256   bytes -> PASS
[Test 3/6] Baud rate: 115200  | Message size: 16    bytes -> PASS
[Test 4/6] Baud rate: 115200  | Message size: 1024  bytes -> PASS
[Test 5/6] Baud rate: 115200  | Message size: 4096  bytes -> PASS
[Test 6/6] Baud rate: 921600  | Message size: 4096  bytes -> PASS
Total Passed: 6 / 6

