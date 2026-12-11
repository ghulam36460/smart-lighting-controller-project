# Project Specification — ESP32-C6 Smart Lighting Controller

## Project purpose

This repository contains an engineering prototype for presence-aware control of an external smart light. An HLK-LD2410C reports occupancy to an ESP32-C6. The firmware computes desired ON/OFF state and sends it to an HTTPS webhook. The controlled light is external; there is no mains-load output on this PCB.

**Current state:** firmware starter and a routed four-layer KiCad board are available. KiCad DRC passes, but the schematic has remaining ERC warnings and no board, RF, electrical-safety, or end-product validation has been completed. The design is not released for mains connection or production.

## Architecture

```mermaid
flowchart LR
  AC[AC input] --> PROTECT[Fuse, MOV, X2 capacitor]
  PROTECT --> ACPSU[IRM-10-5 isolated 5 V supply]
  ACPSU --> RAIL5[5 V rail]
  RAIL5 --> RADAR[HLK-LD2410C]
  RAIL5 --> BUCK[TSR 2-2433, 3.3 V buck]
  BUCK --> ESP[ESP32-C6-WROOM-1-N4]
  RADAR --> UART[UART 256000 baud]
  UART --> ESP
  USB[USB-C programming/debug] --> ESP
  ESP --> HTTPS[HTTPS set-state webhook]
  HTTPS --> LIGHT[External smart-light integration]
```

## Current hardware baseline

| Reference | Part / purpose |
| --- | --- |
| J1 | Two-position AC input terminal. Mains use is not approved. |
| F1 | 1 A, 250 V time-delay fuse and 5×20 mm holder assembly. Coordination, interrupt rating, fault current, and clearances need qualified review. |
| MOV1, C3 | Across-line surge suppressor and X2 capacitor. Ratings and EMC/safety suitability need review for the chosen supply and application. |
| PS1 | Mean Well IRM-10-5 isolated 5 V, 2 A AC/DC module. Follow the current [manufacturer data](https://www.meanwell.com/Upload/PDF/IRM-10/IRM-10-SPEC.PDF) and enclosure derating. |
| U1 | TRACO TSR 2-2433 non-isolated 3.3 V, 2 A buck, 4.75–36 V input. Pin 1 = +Vin, pin 2 = GND, pin 3 = +Vout. See [manufacturer data](https://www.tracopower.com/sites/default/files/products/datasheets/tsr2_datasheet.pdf). |
| U2 | Espressif ESP32-C6-WROOM-1-N4 Wi-Fi/BLE/802.15.4 module. Review the [ESP32-C6 module layout guide](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c6/pcb-layout-design.html) and finished enclosure. |
| U3 | Hi-Link HLK-LD2410C mmWave presence sensor. UART at 256000 baud; the sensor OUT signal and UART levels must be verified on the selected module. |
| J2 | GCT USB4105-GF-A USB-C connector for native USB Serial/JTAG. CC pins have sink pull-downs; VBUS does not power the board. See the [GCT USB4105 family](https://gct.co/connector/usb4105). |
| SW1, SW2 | GPIO9 BOOT and EN/RESET buttons. GPIO9 strap behavior must be checked at low voltage. |
| R7, R6 | 1 kΩ series resistor from radar TX to ESP32 RX; optional 2 kΩ shunt is DNP because the chosen radar TX is treated as 3.3 V logic. Verify levels at the module pins before operation. |

The complete reference-designator BOM is generated as [`BOM-all.csv`](../hardware/manufacturing/review-candidate/BOM-all.csv) and [`BOM-populated.csv`](../hardware/manufacturing/review-candidate/BOM-populated.csv). The second omits DNP parts.

## Firmware behavior and feature boundary

- LD2410C normal-report UART parser, presence state, stale-report handling, and 30-second clear timeout.
- Wi-Fi configuration through ESP-IDF menuconfig. Default firmware configuration is sensor-only.
- Bearer-token-protected HTTP `/status` endpoint. Keep it on an access-controlled local network; HTTP does not protect the token from local traffic observation.
- HTTPS webhook with certificate verification, SNTP time synchronization, bounded retry, and desired-state resend after network reconnection.
- HTTP success means the remote endpoint accepted a request. It does not confirm the light physically changed.
- Native Zigbee commissioning/control, Bluetooth provisioning, dimming/RGB, direct relay/triac switching, and OTA are not implemented.

## PCB and manufacturing basis

- Four copper layers; current route uses F.Cu and B.Cu for signals and inner ground planes for reference/return.
- Nominal thickness 1.6 mm; current board outline is approximately 160 × 100 mm. The actual fabrication stack-up and impedance target have not been agreed with a vendor.
- KiCad DRC with schematic parity reports zero violations, unconnected pads, and footprint errors. Schematic ERC still has off-grid and unconnected-wire warnings.
- Current Gerbers, drills, placements, drawings, and 3D model are under [`hardware/manufacturing/review-candidate/`](../hardware/manufacturing/review-candidate/). They remain engineering review outputs.
- USB D+/D− geometry has not been field-solver checked or impedance tested. The ESP32-C6 guide calls for 90 Ω ±10%, equal pair lengths, and minimal layer transitions.
- Antenna clearance, creepage/clearance, primary-secondary separation, fuse coordination, thermal behavior, EMI/EMC, and enclosure safety remain open.

## Supported tools

- KiCad 10.0.8 for schematic/board checks and fabrication review outputs.
- ESP-IDF v6.1.1 for firmware target builds; see [`firmware/README.md`](../firmware/README.md).
- Host tests are run with `./firmware/tests/run_host_tests.sh`.

## Design decisions

1. The isolated AC/DC supply is currently Mean Well IRM-10-5, replacing the earlier HLK-PM01 reference in the original Flux documents.
2. The 3.3 V regulator is the TSR 2-2433 buck, replacing the AMS1117-3.3 linear regulator. Confirm the 5 V rail stays above the converter's 4.75 V minimum through ripple and transient conditions.
3. Radar TX uses a 1 kΩ series part and a 2 kΩ DNP shunt; do not stuff the shunt without an electrical reason backed by measured interface levels.
4. The project requests external light state through a webhook; it does not implement or claim Zigbee control or direct mains switching.
5. Original documents bundled in `hardware/flux-export/assets/documents/` are retained for provenance. Use `docs/` for the current state.
