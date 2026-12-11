# Smart lighting firmware

Adapted from §7.7 of Smart Lighting PCB Complete Report. The original C alternative omitted Wi-Fi initialization, endpoint registration and useful Zigbee integration. This project uses an ESP-IDF C starter with an external HTTPS lighting bridge; it does not claim native Zigbee support. `reference/pdf-rust-and-zigbee-excerpts.txt` is unbuilt reference material and must not be flashed.

## Pin map

- USB Serial/JTAG: D− GPIO12, D+ GPIO13 (dedicated controller; not application GPIO).
- BOOT: GPIO9 active low at reset; RESET: EN active low.
- Radar UART1: ESP TX GPIO4 → radar RX, ESP RX GPIO5 ← radar TX through a 1 kΩ series resistor. The optional 2 kΩ shunt is marked DNP because the selected LD2410C interface is treated as 3.3 V logic. Verify the exact module variant’s levels and power-off behavior on hardware. UART is 256000 baud, 8-N-1, no flow control. GPIO6 is connected to radar OUT but unused. The parser accepts basic/normal reports, not engineering mode.
- No on-board load is switched. The LED is a power indicator. USB VBUS does not power the board. Keep mains disconnected for all firmware work; use only verified isolated low-voltage board power.

## Build, configure and flash

Install ESP-IDF v6.1.1 for ESP32-C6 and activate its environment. From this directory:

```sh
idf.py set-target esp32c6
idf.py menuconfig  # Smart lighting: Wi-Fi, status token, HTTPS webhook
idf.py build
idf.py -p PORT flash monitor
```

The default configuration has no credentials and runs sensor-only. To start Wi-Fi, configure a 2.4 GHz WPA2/WPA3 network and a random 16-64 character status bearer token (32 or more recommended). The `/status` endpoint requires `Authorization: Bearer YOUR_TOKEN`; missing or invalid tokens receive HTTP 401. `sdkconfig` and build output are ignored by Git. Never share a firmware binary built with your Wi-Fi credentials or token.

If needed, hold BOOT, tap RESET, then release BOOT to enter the ROM loader. Replace `PORT` with the USB Serial/JTAG port. Flash size is 4 MiB.

## HTTPS webhook and status API

Configure an `https://` webhook URL. Plain HTTP webhook URLs are rejected. The ESP HTTP client verifies the endpoint with the ESP-IDF root certificate bundle and waits for SNTP time synchronization before sending. If DNS, NTP, or TLS verification fails, delivery is deferred. See Espressif's documentation for [certificate-verified HTTPS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c6/api-reference/protocols/esp_http_client.html) and [SNTP time synchronization](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c6/api-reference/system/system_time.html).

The webhook receives `POST` with `Content-Type: application/json` and body `{"on":true}` or `{"on":false}`. The endpoint must set, not toggle, the external light and return HTTP 2xx when accepted. Failures retry with capped exponential backoff. On Wi-Fi reconnection, the current desired state is sent again. A Home Assistant webhook should use a long random ID, an HTTPS endpoint with a trusted certificate, and local-only scope.

The `/status` endpoint itself uses HTTP. Its bearer token is visible to devices that can observe local Wi-Fi traffic. Keep the device on a trusted, access-controlled LAN, do not forward its port, and do not expose it to the internet. Use a TLS reverse proxy for remote access.

Read `GET /status` at the device IP printed over USB. `presence:null` means there is no valid report for 2 seconds or no report yet. `light_on` is desired state, not actual lamp feedback. `last_delivered` is the last desired state accepted with HTTP 2xx, not proof that the light changed. Any moving or still target requests ON; the controller requests OFF 30 seconds after the last occupied report, including on sensor silence.

## Host tests

Run the parser, presence-policy, delivery-retry, and token tests with AddressSanitizer and UBSan:

```sh
./tests/run_host_tests.sh
```

These host tests do not replace an ESP-IDF target build or physical-device testing. Before connecting a light, test webhook failures and recovery against a controlled HTTPS endpoint, then complete the low-voltage steps in [`../docs/selv-board-bring-up-plan.md`](../docs/selv-board-bring-up-plan.md). No on-target validation is claimed yet.

Not implemented: native Zigbee commissioning/control, Bluetooth provisioning, dimming/RGB, direct relay/triac switching, and OTA updates.
