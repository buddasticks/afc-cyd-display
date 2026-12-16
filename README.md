# TurtleScreen CYD for BoxTurtle AFC

A small touchscreen controller for a BoxTurtle / AFC filament system on a Klipper printer. It runs on the cheap **ESP32-2432S028R** ("CYD", Cheap Yellow Display) and shows lane and tool status live from Moonraker, with programmable buttons for AFC commands.

This project is based on [tj3dp/TurtleScreen](https://github.com/tj3dp/TurtleScreen), which is itself based on the original [sbtoonz/TurtleScreen](https://github.com/sbtoonz/TurtleScreen). The CYD hardware support draws on [witnessmenow's CYD work](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display).

---

## Features

- **Live lane status:** four lane tiles (T0 to T3), each coloured by its filament LED, plus hub and tool status.
- **Tap a lane to act on it:** Load Lane, Eject Lane, or Change Tool (`BT_CHANGE_TOOL LANE=n`).
- **Two swipeable pages:** swipe left on the lane page to reach the second page, swipe right to return.
- **Programmable buttons:** change any button's label and G-code from a web page on the device. Nothing needs recompiling.
- **Wi-Fi setup portal:** configure Wi-Fi and the printer address from a browser, no code changes needed.
- **Over-the-air firmware update:** `/update` on the device's web address.

---

## Hardware

| Part | Notes |
|---|---|
| ESP32-2432S028R (CYD) | 2.8" ILI9341 240x320 display, XPT2046 touch, USB-C or Micro-USB power |
| Printer | Klipper with Moonraker and the [AFC](https://github.com/ArmoredTurtle/AFC-Klipper-Add-On) add-on |
| Enclosure | STL files in [`case/STL`](case/STL/) |

Power supply: USB-C or USB-Micro cable, or 5 V on the serial port connector (VIN/GND). Use one supply at a time.

---

## Case

STL files for the enclosure are in [`case/STL`](case/STL/).

![case](case/IMG/case.png)

## CYD pinout

![cyd_pinout](case/IMG/cyd_pinout.png)

---

## Screens

### Lane page

| Area | Contents |
|---|---|
| Top row | Lane 1 to 4 tiles, showing lane number and tool (T0 to T3), coloured by filament LED |
| Status bar | Hub state and the loaded tool |
| Bottom panel | Unload, AFC Brush, AFC Park, G28 (all programmable) |

Tapping a lane opens its own screen with **Load Lane**, **Eject Lane**, **Change Tool**, and **Back**.

### Second page

Swipe left on the lane page to open it. It has six programmable buttons: **AFC Unselect** plus five spares.

---

## Setup

### 1. Build and flash

Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI), open the project folder, and run:

```bash
pio run -e sunton_320_240 -t upload --upload-port COM8
```

Replace `COM8` with your port. If the upload fails with "No serial data received", hold the **BOOT** button while you plug the board in or press RESET, then retry. Many CYD boards need this.

Serial monitor:

```bash
pio device monitor -p COM8 -b 115200
```

### 2. Connect to Wi-Fi

On first boot, or when no Wi-Fi is saved, the board creates an access point:

- **Network:** `DeviceSetupAP`
- **Password:** `setup1234`
- **Address:** `192.168.4.1`

Join that network, open `192.168.4.1` in a browser, and enter:

- your Wi-Fi SSID and password
- your printer's IP address or hostname, without `http://` or a port (for example `192.168.1.89` or `sv08.local`)

The board saves these and connects. Its own address on your network then appears on the serial monitor, and the same setup page is reachable there.

> **Security note:** the setup access point password is fixed in `src/wifi_manager.cpp`. Change it before using the device anywhere shared.

### 3. Set up the buttons (optional)

Open the device's address in a browser and click **Button setup**, or go to `/buttons`.

- Each button has a **label** and a **G-code command**.
- Type `|` in a label to start a new line, for example `AFC|Unselect`.
- Leave a command empty to make that button do nothing. Its label turns grey on the display.
- Click **Save and restart**. The board restarts after a few seconds so the display picks up the new values.

Button settings are kept in the board's flash, so they survive reboots and firmware updates that don't erase flash.

Default buttons:

| Button | Default command |
|---|---|
| Unload | `BT_TOOL_UNLOAD` |
| AFC Brush | `AFC_BRUSH` |
| AFC Park | `AFC_PARK` |
| G28 | `G28` |
| AFC Unselect | `AFC_UNSELECT_TOOL` |
| Spare 1 to 5 | (empty) |

---

## Calibration

The display orientation and touch mapping are set in two places.

### Display rotation

`src/lvgl_hal.cpp`:

```cpp
#define SUNTON_TFT_ROTATION 1   // 1 = landscape, upright; 3 = landscape turned 180 degrees
```

### Touch mapping

`drivers/LGFX_SUNTON_ESP32_320_240.hpp`, touch block:

```cpp
cfg.offset_rotation = 2;        // try 0 to 7 if touch is off by 90 degree steps
```

`src/lvgl_hal.cpp` also has a software Y-axis flip for this board:

```cpp
#define TOUCH_FLIP_Y 1          // mirror touch Y to match the upright display
```

Set `TOUCH_DEBUG` to `1` in `src/lvgl_hal.cpp` to print raw and mapped touch coordinates over serial while you calibrate. Set it back to `0` when you're done.

---

## Printer side

The board polls Moonraker about once a second for these objects:

- `AFC`
- `AFC_lane lane1` to `AFC_lane lane4`
- `AFC_extruder extruder`
- `AFC_hub HTLF_1`

The query is in `AFC_QUERY_PATH` in `src/api_fetch.h`. If your AFC unit names differ, change the names there.

The button commands are sent through Moonraker's G-code queue, so any AFC macro or G-code command works.

---

## Known limits

- Reads lanes 1 to 4 and a single extruder. Extra lanes or extruders would need the query and parser extended.
- Targets AFC 1.3.0 with an HTLF hub. Other AFC layouts may not show data correctly.
- The web pages have no login. Anyone on the same network can change button commands, which move the printer. Keep the device on a trusted network.
- Lane and tool colours come from the lane's `filament_status_led` value.

---

## Project layout

| Path | Contents |
|---|---|
| `src/` | Firmware: Wi-Fi and web portal, Moonraker polling, display setup, custom buttons |
| `ui_cyd/` | LVGL screens and widgets. `screens/` holds the lane and function screens |
| `drivers/` | LovyanGFX panel, bus and touch configuration for the CYD |
| `SquareLine/` | SquareLine Studio project files for the UI |
| `case/` | Enclosure STL files and images |
| `board/` | PlatformIO board definitions |

**Note:** `ui_cyd/ui_events.cpp` and `ui_cyd/screens/ui_LaneSelect.c` and `ui_LaneFunctions.c` have hand-written additions. If you re-export these screens from SquareLine Studio, the additions will be overwritten.

---

## Credits

- [tj3dp/TurtleScreen](https://github.com/tj3dp/TurtleScreen): the base this project was modified from
- [sbtoonz/TurtleScreen](https://github.com/sbtoonz/TurtleScreen): the original TurtleScreen project
- [witnessmenow/ESP32-Cheap-Yellow-Display](https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display): CYD pinout and reference
- [ArmoredTurtle/AFC-Klipper-Add-On](https://github.com/ArmoredTurtle/AFC-Klipper-Add-On): AFC for Klipper
- [LVGL](https://lvgl.io/), [LovyanGFX](https://github.com/lovyan03/LovyanGFX), [ESPAsyncWebServer-esphome](https://github.com/ottowinter/ESPAsyncWebServer-esphome), [ArduinoJson](https://arduinojson.org/)

See [`LICENSE`](LICENSE) for licence terms.
