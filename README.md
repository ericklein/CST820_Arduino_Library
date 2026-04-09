# CST820 Arduino Library

A compact Arduino library for the Hynitron CST820 capacitive touch controller.

## Contents

- `CST820` — low-level I2C touch driver
- `CST820Helper` — optional higher-level helper for:
  - one event per touch session on release
  - tap detection
  - long press detection
  - swipe left / right / up / down

## Layout

- `src/CST820.h`, `src/CST820.cpp`
- `src/CST820_Helper.h`, `src/CST820_Helper.cpp`
- `examples/CST820_Helper_Example/CST820_Helper_Example.ino`

## Notes

- The core driver intentionally omits gesture-register support because the tested CST820 firmware returned reliable coordinates but not reliable runtime gesture codes.
- The helper implements host-side gesture detection from touch sessions.
- The library currently targets ESP32-class boards and uses the global `Wire` instance.

## Installation

Copy the `CST820_Arduino_Library` folder into your Arduino `libraries` directory, or install the ZIP from the Arduino IDE.
