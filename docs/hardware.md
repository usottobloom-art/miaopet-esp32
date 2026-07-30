# Hardware profile

## Verified target

- Device: 学而思“小喵编程机” hardware used by the project owner.
- MCU: ESP32-D0WD revision 1.
- Flash: 4 MB.
- Display: ST7735, 160×128 physical pixels, landscape orientation.
- Input: four-direction pad plus A and B buttons.
- Audio: passive buzzer on GPIO 14.

## Display bus

| Signal | GPIO |
|---|---:|
| MOSI | 23 |
| SCLK | 18 |
| CS | 5 |
| DC | 4 |
| RESET | 19 |

The firmware uses `TFT_eSPI` with a 30 MHz write clock and 16 MHz read clock.

## Verification boundary

The current source has been built and flashed on one device model. A public
hardware guide still needs:

- board front/back photographs and exact hardware revision;
- a complete button GPIO table and evidence for external pull resistors;
- power-path, USB and battery documentation;
- boot-strap pin behavior when buttons are held during power-on;
- current draw with screen on/off and low-voltage behavior;
- cold boot, watchdog reset and unplug/replug recovery results.

Do not infer compatibility with another ESP32 handheld only from matching MCU
and display model.
