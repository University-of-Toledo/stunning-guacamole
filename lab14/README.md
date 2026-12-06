# Lab 14: Button with Debounce

Reads an active-low push-button on GPIO23 using `libgpiod` with an internal pull-up resistor, filters mechanical contact bounce using `CLOCK_MONOTONIC`, and drives an LED on GPIO17.

## Debounce Algorithm & Thresholds
- **Time-Based Stability Debounce (`30 ms` threshold):** Whenever the raw button state changes, a `CLOCK_MONOTONIC` timestamp is recorded. A state change is accepted only after the raw reading remains unchanged for at least **30 ms**. Most tactile push-buttons bounce for 5–20 ms, so 30 ms reliably filters contact chatter without adding noticeable input lag.
- **Polling Interval (`2 ms`):** The loop samples GPIO23 every 2 ms (`2,000,000 ns`), giving 15 samples across the 30 ms stability window while keeping CPU usage minimal.
- **Active-Low Logic:** Because GPIO23 uses `GPIOD_LINE_BIAS_PULL_UP` and the button connects to GND, `GPIOD_LINE_VALUE_INACTIVE` (`0`) corresponds to a button press and `GPIOD_LINE_VALUE_ACTIVE` (`1`) corresponds to released.

## Build & Run
```bash
make
./button_debounce
```
Press **Ctrl+C** for a clean exit that turns the LED off and releases both GPIO lines.
