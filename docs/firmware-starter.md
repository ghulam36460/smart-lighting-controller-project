# Firmware Starter

[Download ESP-IDF source, parser tests and PDF reference excerpts](https://cdn2.flux.ai/flux-comment-files/files/commentFileId-49c73d92db9feb456ab581e03528a2a47814089cf17b7d48a05c92032d0b7242.zip?GoogleAccessId=fleet-agent-worker%40graviton-mvp.iam.gserviceaccount.com&Expires=4950611545&Signature=ACu%2FG0UzRHchANunSCUiseA1eKgr04899tjQntoOjcVsrE8hnKDi57tlsF48WXCNgWfLvvCaCEeshoiB0tdkagRwwqSBnGVPvM9zMPRV0%2FpRBluu%2BLlcb15zroXWr6YEvCy9Dfi0BTpHLy%2F6ETLQswQyfOVednXFy87UdEM%2FsDb9jtLU1pTYCzj5lfh%2Bd60aiCJaxTIq9R3dZdSlXKEMzhMv%2BzapFl8O8%2FF1lMUotESrfbBP3tF0tny4xAatlVXVgP6w7QaaY4%2B4nO5LsVWKT725%2B%2Bzt488618rtdtY7RqMCkOCjusW1kAyY2o9mFBZ3Y3BiyqbuX5%2FIRQhQx%2FNh5w%3D%3D). The starter adapts §7.7 of the [original report](https://cdn.flux.ai/project/chat/attachments/Smart_Lighting_PCB_Complete_Report-b0721b60-98a7-45e9-b52a-a0d14d0a68d4.pdf). The Rust and Zigbee excerpts are reference only, not a buildable second project.

## Live schematic pin map

| Function | Pin |
|---|---|
| Native USB Serial/JTAG | D− GPIO12, D+ GPIO13 |
| BOOT / RESET | GPIO9 / EN, active low |
| Radar UART1 | ESP TX GPIO4 → radar RX; ESP RX GPIO5 ← radar TX via divider |
| Radar OUT | GPIO6 wired, not used by firmware |

The USB connector does not power the board. Keep mains disconnected and use verified isolated low-voltage bench power for programming. The board has no load switch; LED1 is a power indicator.

## Build and verify

Use ESP-IDF v5.3.2 for ESP32-C6. From the extracted folder run `idf.py set-target esp32c6`, `idf.py menuconfig`, then `idf.py build` and `idf.py -p PORT flash monitor`. If necessary, hold BOOT, tap RESET, then release BOOT to enter the ROM loader. In menuconfig, **Smart lighting** contains Wi-Fi credentials and the optional webhook. Credentials are compiled in; keep your configured build and sdkconfig private. With no credentials the default is sensor-only. The parser passed host ASan/UBSan tests for states 0–3, fragmented frames, seven malformed fields, truncation recovery, embedded footer and 100,000 noise bytes. USB, sensor and network behavior have not been verified on hardware.

## Lighting behavior

The parser consumes normal LD2410C UART reports at 256000 baud, 8N1. Occupancy requests ON; 30 seconds after the last occupied report it requests OFF. Status marks reports stale after 2 seconds. On a trusted LAN the firmware exposes `GET /status` and can POST `{"on":true}` or `{"on":false}` to a configured local HTTP webhook. The receiver must explicitly set, not toggle, the external lamp and return HTTP 2xx. A 2xx response is not lamp-state feedback. See the ZIP README for a Home Assistant mapping and bench checks; do not expose the endpoints to the internet.

Native Zigbee, dimming/color, production Rust, OTA, BLE/Matter, React UI, radar engineering mode and direct PCB load actuation are not part of this starter.

## Build handoff

Target build and binary export are not verified. The ESP-IDF v5.3.2 checkout is in `/root/work/lighting/sdk`, with source in `/root/work/lighting/fw` on project computer `lighting-firmware`. The first installer hit a nested virtual environment; using system Python exposed a constraints download failure. A no-constraints install/build job (`0849fa0f-ddf7-4d1d-b8e3-7409b77aa02a`) was still running at the last check, with intermittent HTTP 403 dependency lookup messages. Inspect `/root/work/lighting/install-unconstrained.log` and `build.log` before resuming. The ZIP was tested with `unzip -t`; it is source only. After a successful build, capture the warning count, size report and flash offsets and export the app, bootloader, partition table, ELF and map.