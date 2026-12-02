# Lab 20 - Serial Loopback

Author: Ozzy Finnegan

## Configuration

- Disabled serial console login and enabled serial hardware using raspi-config.
- Rebooted and verified no active serial getty services.

## Changes

- Used /dev/ttyAMA0 because /dev/serial0 points to the Raspberry Pi 5 debug UART.
- Used two jumper wires and a breadboard to connect GPIO14 (TXD) to GPIO15 (RXD) due to available materials.
- Added a two-second read timeout using poll() to prevent indefinite blocking.

## Test Results

| Baud Rate | Bytes Sent | Bytes Received | Result |
|---|---|---|---|
| 9600 | 24 | 24 | PASS |
| 57600 | 24 | 24 | PASS |
| 115200 | 24 | 24 | PASS |

- Compiled successfully with -Wall -Wextra -Werror.
- Valgrind: 0 memory leaks, 0 errors.
