# Pixel lightbox

A 16 x 16 pixel lightbox in a wooden shadow box. Everything runs on one ESP32, which serves its own web page at `http://lightbox.local`. There is no cloud server.

Firmware version: 0.7.1

## What it does

- Clock, weather and moon phase, from the US National Weather Service
- Daily schedule, holiday and season themes
- 24 animations, sound pictures, pixel art and GIF uploads
- Pong, played from a phone
- Automatic dimming, a power limit and a heat cutoff
- Firmware updates over Wi-Fi

## Parts and pins

| Part | Pins |
|---|---|
| ideaspark ESP32 (WROOM-32, 4 MB) with built-in OLED | OLED on SDA 21, SCL 22 (address 0x3C) |
| 16 x 16 WS2812B panel | Data 16 |
| VEML7700 light sensor | SDA 21, SCL 22 (address 0x10) |
| KY-040 rotary encoder | CLK 18, DT 19, SW 23 |
| DS18B20 temperature sensor, inside the box | 4 |
| INMP441 microphone | SCK 26, WS 25, SD 32 |

Power: 5 V supply, barrel jack, 5 A fuse, switch, then the panel and the ESP32. The LED current limit is set on the web page.

## Build the firmware

1. Arduino IDE with the `esp32` board package 4.0.0.
2. Libraries: U8g2, OneWire, DallasTemperature, ArduinoJson 7.
3. Optional: copy `private.h.example` to `private.h` and enter your location. You can also set it on the web page.
4. Open `firmware/lightbox/lightbox.ino`. Board: ESP32 Dev Module. Partition scheme: Minimal SPIFFS.
5. Upload over USB, or use Sketch > Export Compiled Binary and install the plain `lightbox.ino.bin` (not the `merged` one) from the web page.

When adding a scene, add it at the end of the lists in `scenes.h` and `matrix.h`. Saved settings refer to scenes by number.

## 3D-printed parts

| File in `hardware/stl` | Print | Use |
|---|---|---|
| `lightbox_grid_full_10mm` | 1 | Light grid between the LEDs and the diffuser |
| `backing_plate` | 1 | Holds the panel against the grid |
| `plate_clip_x4` | 1 set | Holds the backing plate in the box |
| `corner_cleat_single_magnet` | 4 | Magnetic mounts for the cover |
| `back_cover` | 1 | Holds the boards and controls |
| `light_sensor_shelf` | 1 | Outside the cover |
| `switch_collar` | 1 | Holds the power switch, with a cable tie |

The Python files in `hardware/source` need `manifold3d` and `trimesh` (`fit_tile.py` also needs `matplotlib`). The `.scad` files open in OpenSCAD.
