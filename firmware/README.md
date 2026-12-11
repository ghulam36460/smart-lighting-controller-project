# Smart lighting firmware starter

Adapted from §7.7 of Smart Lighting PCB Complete Report. The original C alternative omitted Wi-Fi initialization, endpoint registration and useful Zigbee integration. This starter uses a configurable local HTTP bridge instead of claiming native Zigbee support. `reference/pdf-rust-and-zigbee-excerpts.txt` preserves the PDF Rust/FFI path as unbuilt, incomplete reference text (PDF formatting may affect code); do not flash it.

## Pin map confirmed from the live Flux schematic

- USB Serial/JTAG: D− GPIO12, D+ GPIO13 (dedicated controller; not application GPIO).
- BOOT: GPIO9 active low at reset; RESET: EN active low.
- Radar UART1: ESP TX GPIO4 → radar RX, ESP RX GPIO5 ← radar TX via divider. 256000 baud 8-N-1, no flow control, SDK default UART clock. GPIO6 is wired to radar OUT but unused by the starter. Parser expects normal/basic reports, not engineering mode. See [ESPHome's LD2410 protocol implementation](https://github.com/esphome/esphome/blob/dev/esphome/components/ld2410/ld2410.cpp) and PDF §7.3.
- No on-board load is switched. The LED is a hardwired power indicator. The schematic does not use USB VBUS to power the board. For bench flashing, keep mains disconnected and have a qualified person provide verified isolated low-voltage board power. Do not connect a computer to a mains-energized prototype as a substitute for safe bring-up.

## Install, configure and flash

Install Espressif ESP-IDF v5.3.2 for esp32c6 and activate its environment. From this directory:

```sh
idf.py set-target esp32c6
idf.py menuconfig  # Smart lighting: SSID, password and optional webhook URL
idf.py build
idf.py -p PORT flash monitor
```

If needed, hold BOOT, tap RESET, then release BOOT to enter the ROM loader. Replace `PORT` with the USB Serial/JTAG port. Flash size is 4 MiB. No credentials are supplied; the default build is sensor-only. Credentials and webhook URL set in menuconfig are embedded in your local build, so do not share that build or its sdkconfig.

## Behavior and lighting bridge

On a trusted LAN, enter the 2.4 GHz WPA2/WPA3-compatible network and a local `http://` endpoint. Firmware sends `POST` with `Content-Type: application/json` and body `{"on":true}` or `{"on":false}`. Your endpoint must set (not toggle) the external light and return HTTP 2xx when accepted; failed deliveries retry the current desired state. Example Home Assistant webhook automation: allow POST, use a long random webhook ID and local-only scope, then use `trigger.json.on` to choose `light.turn_on` or `light.turn_off` for your own light entity. Set the URL to `http://HOME_ASSISTANT:8123/api/webhook/YOUR_ID`. Do not expose this plain-HTTP starter or the status route to the internet.

Read `GET /status` on the device IP printed over USB. `presence:null` means no valid report for 2 seconds or no report yet; `light_on` is desired state, not actual lamp feedback; `last_delivered` indicates the last HTTP 2xx response, not proof that the lamp changed. Any moving or still target turns desired state on. It turns off 30 seconds after the last occupied report, including on sensor silence; network dispatch can add latency. The first valid report establishes initial desired state; before that nothing is sent. Timing uses FreeRTOS ticks.

Not included: native Zigbee commissioning/control, Rust production build, dimming/color, OTA, BLE/Matter, React UI, radar engineering mode, sensor settings and direct load switching.

## Repeat parser test

```sh
clang -std=c11 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined \
  -fno-omit-frame-pointer -I main tests/test_radar.c main/radar.c -o /tmp/test_radar
/tmp/test_radar
```

On hardware, validate USB enumeration and normal/boot reset, presence and clear on USB logs, then `/status` on Wi-Fi, the two webhook payloads, 30-second timeout, stale detection, and reconnection/retry after gateway loss. Test against a harmless external lamp or logging endpoint first. No on-target validation is claimed.
