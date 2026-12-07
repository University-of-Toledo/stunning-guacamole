# Lab 20: Serial Loopback

Configures `/dev/serial0` in raw mode (`cfmakeraw()`, `VMIN=1`, `VTIME=0`) and verifies byte-for-byte TX-to-RX loopback integrity across multiple baud rates and message lengths.

## `raspi-config` Setup
1. Ran `sudo raspi-config` -> **Interface Options** -> **Serial Port**.
2. Disabled the serial login shell (**No**) while keeping the serial port hardware enabled (**Yes**), then rebooted.
3. Verified `/dev/serial0` exists and no `getty` process is attached to the UART device.

## Wiring
- Single jumper wire connecting **Physical Pin 8 (GPIO14 / TXD)** directly to **Physical Pin 10 (GPIO15 / RXD)**.

## Build & Run
