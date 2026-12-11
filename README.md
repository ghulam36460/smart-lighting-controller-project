# ESP32-C6 Smart Lighting Controller

This repository contains the firmware starter, PCB design sources, manufacturing data, and engineering notes for an ESP32-C6 smart lighting controller with an HLK-LD2410C mmWave presence sensor.

## Project contents

| Folder | Contents |
| --- | --- |
| [`firmware/`](firmware/) | ESP-IDF C firmware starter, radar UART parser, and parser test source. |
| [`hardware/kicad/Layout/`](hardware/kicad/Layout/) | KiCad schematic, PCB, project settings, symbol and footprint libraries, and 3D component models. Open `Layout.kicad_pro` in KiCad. |
| [`hardware/flux-export/`](hardware/flux-export/) | Flux project data and schema with the referenced model and document assets. |
| [`hardware/manufacturing/odbpp-export/`](hardware/manufacturing/odbpp-export/) | ODB++ manufacturing data and its fabrication drawing. |
| [`hardware/manufacturing/gerber-export-index/`](hardware/manufacturing/gerber-export-index/) | Text index describing a Gerber export. The Gerber, drill, placement, and BOM files listed there are not included in this folder. |
| [`hardware/exports/`](hardware/exports/) | Exported PCB layer and assembly drawings, plus the board STEP and GLB models. |
| [`docs/`](docs/) | Project specification, schematic PDF, firmware notes, bring-up plan, and power assessment. |

The documents under `hardware/flux-export/assets/documents/` are identical copies bundled with the Flux project export so that export remains self-contained.

## Firmware quick start

Use ESP-IDF v5.3.2 with the ESP32-C6 tools. From the repository root:

```sh
cd firmware
idf.py set-target esp32c6
idf.py menuconfig
idf.py build
idf.py -p PORT flash monitor
```

See [`docs/firmware-starter.md`](docs/firmware-starter.md) for the pin map, configuration, behavior, and parser test instructions. The current firmware sends desired light state to a configurable local HTTP endpoint; it does not implement native Zigbee control.

## Hardware safety and status

This is an unverified prototype design. Do not connect it to mains. Follow the isolated, current-limited low-voltage bring-up steps in [`docs/selv-board-bring-up-plan.md`](docs/selv-board-bring-up-plan.md). The assessment documents unresolved power, regulator, and radar logic-level issues; no hardware validation or mains safety approval is claimed.

## Upload to GitHub

Create an empty repository on GitHub, then run these commands from this folder (replace the URL with your repository URL):

```sh
git add .
git commit -m "Add smart lighting controller project"
git remote add origin https://github.com/YOUR-USERNAME/YOUR-REPOSITORY.git
git push -u origin main
```

Build output, local ESP-IDF configuration, and KiCad session files are excluded by `.gitignore` files. No license has been selected for this project yet.
