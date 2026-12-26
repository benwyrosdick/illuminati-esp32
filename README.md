# Illuminati (ESP32)

All-in-one ESP32 port of `illuminati`, `illuminati-ui`, and `illuminati-web`. Drives 1-wire addressable NeoPixel strips (WS2812B / WS2811 RGB or SK6812 RGBW) directly from an ESP32 and hosts a self-contained web control interface and REST API.

## Wiring (ESP32-WROOM-32D)

Connect the two control wires from your LED strip to the ESP32:

| LED Strip Wire | ESP32 Pin | Notes |
|---|---|---|
| **Data (DIN / DI)** | **GPIO 18** *(default, changeable in Settings)* | Optional 330Ω–470Ω series resistor near the strip |
| **Ground (GND)** | **GND** | Must share a common ground with the strip's power supply |
| **Power (+5V / +12V)** | External PSU | Power the strip from its dedicated power supply (do not power 50+ LEDs through the ESP32 5V pin) |

## First-Time Setup

1. Power on the ESP32. On first boot it starts a Wi-Fi hotspot named **`Illuminati-Setup`** (open network) and runs a `rainbow` animation at 40% brightness so you can confirm wiring immediately.
2. Connect your phone or laptop to **`Illuminati-Setup`** and open **`http://192.168.4.1`** (most phones open it automatically).
3. Open **Settings → LED Strip Hardware** to configure pixel count, GPIO pin, and LED color order (`GRB`, `RGB`, `GRBW`, `RGBW`, etc.). Use **Test Color Order (R-G-B-W)** to verify channel mapping on the first 4 LEDs.
4. Open **Settings → Wi-Fi Connection**, scan for your home network, enter your password, and click **Connect & Save Wi-Fi**.
5. Once connected to your home network, access the controller at **`http://illuminati.local`** (or its DHCP IP address).

> **Tip:** Hold the ESP32's physical **BOOT** button (`GPIO 0`) for 5 seconds at any time to clear saved Wi-Fi credentials and return to the `Illuminati-Setup` hotspot.

## Features

- **9 routines**: Color routines (`solid`, `chase`, `fade`, `flicker`, `trails`, `twinkle`) + auto-spectrum/standby (`rainbow`, `cycle`, `off`)
- **Live college Basketball & Football tracking**: Background ESPN polling (Core 0, no animation stutter) that detects live scores for the school you pick (Auburn by default) (`+1`, `+2`, `+3`, touchdowns, and wins), flashes + plays a celebration overlay in that school's colors, and automatically restores your previous lights. Includes an optional **Game-Day Ambiance** toggle and instant **Test Celebration** buttons in the **Sports** tab.
- **Built-in palette & themes**: `mardi_gras`, `rainbow`, `xmas`, `easter`, `rgb`, the selected school's colors, plus custom color picker
- **Live runtime configuration**: Pixel count, GPIO pin, RGB/RGBW color order, clock top light & direction, mDNS hostname, and timezone all saved to NVS flash
- **REST & Webhook API** *(interactive docs hosted at **`/docs`** and OpenAPI 3.0 spec at **`/api/openapi.json`**)*:
  - `GET /api/status` — Full status, routines, colors, themes, hardware, network, and live sports state
  - `GET /off` — Turn lights off
  - `GET /routine/<name>?color=ff0000&color=00ff00&brightness=50&delay=100...` — Legacy `illuminati` query API
  - `POST /api/routine` — JSON routine update
  - `POST /api/sports` / `POST /api/sports/refresh` / `POST /api/sports/test` — Configure, poll, or preview team celebrations
  - `POST /api/alert` / `POST /api/alert/stop` — Trigger or cancel a temporary flash + pattern celebration overlay from any external webhook
  - `POST /api/settings` — Update hardware/hostname/timezone
  - `POST /api/test-order` — Run 6-second R-G-B-W channel order test

## Building & Flashing

Requires [PlatformIO](https://platformio.org/):

```bash
pio run                          # Compile firmware
pio run -t upload                # Flash connected ESP32 over USB
pio run -t upload -e esp32dev-ota # Flash wirelessly over Wi-Fi (ArduinoOTA)
pio device monitor               # View serial logs (115200 baud)
```

You can also upload `.pio/build/esp32dev/firmware.bin` directly from any browser under **Settings → Firmware Update (OTA)**, or via `curl`:

```bash
curl -F "firmware=@.pio/build/esp32dev/firmware.bin" http://illuminati.local/api/ota
```
