# Project Specification — ESP32-C6 Smart Lighting Controller

## Project Overview
- **Status:** Draft from uploaded PDF report.
- **Device:** Mains-powered smart lighting controller using ESP32-C6 wireless connectivity and an HLK-LD2410C 24 GHz mmWave presence sensor.
- **Main purpose:** Detect human presence and control a Xiaomi LED ceiling light wirelessly through Zigbee while exposing WiFi/BLE configuration and diagnostics.

## Intended Use
- Installed inside or near a ceiling light enclosure.
- Powered from AC mains through an isolated AC/DC module.
- Prototype-first PCB intended for validation before production safety review.

## What the Device Should Do
- Detect moving and stationary human presence using the LD2410C mmWave sensor.
- Report/process presence data on the ESP32-C6.
- Control a smart LED light wirelessly using Zigbee.
- Provide USB-C programming/debug access.
- Provide a 3.3V power indicator LED.

## Main Features
- ESP32-C6-WROOM-1-N4 module with WiFi 6, BLE 5, Zigbee/Thread.
- HLK-PM01 isolated 5V AC/DC power module.
- AMS1117-3.3 regulator for the ESP32 rail.
- HLK-LD2410C 5V mmWave sensor with UART interface.
- USB-C connector for native USB Serial/JTAG/debug.
- BOOT and RESET buttons.
- AC input protection: fuse, MOV, X2 capacitor.

## System Architecture
```mermaid
flowchart TD
  AC[85-265 VAC input] --> PROT[Fuse + MOV + X2 EMI cap]
  PROT --> PSU[HLK-PM01 5 V isolated supply]
  PSU --> RAIL5[5 V rail]
  RAIL5 --> SENSOR[HLK-LD2410C mmWave sensor]
  RAIL5 --> LDO[AMS1117-3.3 regulator]
  LDO --> RAIL33[3.3 V rail]
  RAIL33 --> MCU[ESP32-C6-WROOM-1-N4]
  SENSOR --> UART[UART 256000 baud + OUT]
  UART --> MCU
  USB[USB-C] --> MCU
  MCU --> ZB[Zigbee wireless LED control]
  MCU --> WIFI[WiFi dashboard / REST API]
```

## Hardware Subsystems
### AC Input and 5V Supply
- AC input: 85–265VAC, 230VAC typical.
- HLK-PM01 output: 5V, 600mA rated, 3W.
- Datasheet recommendation supersedes the report fuse value: HLK-PM01 recommends **1A / 250VAC slow-blow fuse** plus MOV and 0.1uF/275VAC X2 capacitor.
- Maintain at least 6mm creepage between AC and low-voltage DC domains.

### 3.3V Rail
- AMS1117-3.3 converts 5V to 3.3V.
- Datasheet requires 10uF input and 22uF output capacitor for stability.
- Thermal check: estimated ESP32 peak supply capability requirement is 0.5A. At full 0.5A, AMS1117 dissipates about (5V - 3.3V) x 0.5A = 0.85W, so copper area and thermal review are required. Typical operation should be lower.

### ESP32-C6 MCU / Wireless
- ESP32-C6-WROOM-1-N4 powered from 3.3V.
- EN requires pull-up and RC delay; datasheet suggests 10k and typically 1uF.
- ESP32-C6 native USB uses IO12 = USB_D- and IO13 = USB_D+.
- PDF used GPIO18/GPIO19 for USB, but the ESP32-C6 module datasheet identifies IO12/IO13 as USB D-/D+. The schematic should follow the datasheet.
- Boot-mode pins for ESP32-C6 use GPIO8/GPIO9, not the older ESP32 GPIO0 convention. The PDF’s GPIO0 BOOT assumption is flagged for review.

### mmWave Sensor
- HLK-LD2410C powered from 5V, supply capacity >200mA.
- Average current about 79mA.
- UART default: 256000 baud, 1 stop bit, no parity.
- OUT logic level is 3.3V; safe to connect directly to ESP32 GPIO.
- Sensor UART TX level is not clearly stated beyond IO level 3.3V in datasheet; the PDF specifies a 1k/2k divider before ESP32 RX, so that divider is retained conservatively.

### USB-C
- USB-C 2.0 sink/debug connector.
- CC1 and CC2 each require independent 5.1k pull-down to GND.
- USB 2.0 full-speed only for ESP32-C6 native USB Serial/JTAG; differential impedance is less critical than high-speed USB but the pair should still be short and routed together.

## Interfaces and Connections
- AC mains input to HLK-PM01 through protection network.
- 5V rail to LD2410C and AMS1117 input.
- 3.3V rail to ESP32-C6, power LED, boot/reset pull-ups.
- LD2410C UART_Tx -> divider -> ESP32 UART RX GPIO5.
- ESP32 GPIO4 UART TX -> LD2410C UART_Rx.
- LD2410C OUT -> ESP32 GPIO6.
- USB-C D+/D- -> ESP32 IO13/IO12.

## Power Tree and Power Budget
| Rail | Load | Typical | Peak / Design Allowance |
|---|---:|---:|---:|
| 5V | HLK-LD2410C | 79mA | >200mA supply capacity required |
| 5V -> 3.3V LDO | ESP32-C6 module | variable | 500mA external supply capability per datasheet |
| 3.3V | Power LED | ~1mA | ~1.3mA with 1k resistor |
| 5V source | Total design allowance | ~200mA class | ~700mA worst-case if ESP32 peak and sensor max occur together |

**Important:** HLK-PM01 is rated 600mA continuous at 5V. A simultaneous ESP32 500mA design allowance plus sensor >200mA exceeds 600mA, so firmware/power validation must verify real current draw or the supply/regulator strategy should be upgraded.

## Manufacturing and Assembly Expectations
- Prototype PCB: 2-layer FR4, 60mm x 45mm, 1.6mm, 1oz copper, HASL.
- Production PCB target: 4-layer FR4, ENIG.
- Minimum trace/spacing: 0.15mm / 6mil.
- AC/DC isolation and creepage must be reviewed before real mains use.

## Firmware-Relevant Hardware Requirements
- ESP32-C6 Arduino/PlatformIO starter code should configure:
  - LD2410C UART at 256000 baud.
  - Presence OUT input GPIO.
  - USB Serial/JTAG debug.
  - WiFi configuration placeholders.
  - Zigbee control placeholder for the target Xiaomi light.

## Physical Design Expectations
- ESP32 antenna must be at a board edge with a copper-free keepout on all layers.
- Keep AC input/protection/HLK-PM01 separated from DC logic.
- Place decoupling capacitors close to ESP32, AMS1117, and LD2410C supply pins.

## Important Design Decisions
- Follow datasheets over the PDF where conflicts exist:
  - USB pins: IO12/IO13, not IO18/IO19.
  - HLK-PM01 fuse: 1A slow-blow recommended, not 3.15A.
  - ESP32-C6 boot pins: GPIO8/GPIO9 control boot mode; GPIO0 is not the download-mode pin for C6.
- Relay/load output in the PDF is incomplete and is not implemented as a mains-load switching circuit without a full relay/triac/SSR driver specification and safety review.

## Assumptions
- Mains input connector/terminal is needed even though not specified as a BOM line.
- USB-C VBUS is for debug/host presence only and is not tied to the 5V mains-derived rail unless a safe power OR-ing strategy is added later.
- The smart light is controlled wirelessly; no direct LED power switching is included.

## Change Notes
- Initial specification created from uploaded PDF and datasheet checks on 2026-05-30.
