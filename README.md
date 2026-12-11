# ESP32-C6 Smart Lighting Controller

Firmware and four-layer KiCad design for an ESP32-C6 presence controller with an HLK-LD2410C mmWave sensor. The firmware requests light state through an HTTPS webhook; this board has no relay, triac, or other direct lamp-load output.

> **Engineering prototype only. Do not connect this board to mains or use it to control life-safety lighting.** KiCad DRC is clean, but the design has not been manufactured, electrically safety-reviewed, RF-validated, or tested on hardware. Current fabrication files are review candidates only.

## Current status

- Routed four-layer PCB with signals on the outer copper layers and ground pours on the inner layers.
- KiCad 10 DRC: zero violations, zero unconnected pads, and zero footprint/schematic parity errors.
- KiCad 10 ERC: zero errors; 152 warnings remain (141 off-grid endpoints and 11 unconnected wire endpoints). See the full report under [`hardware/manufacturing/review-candidate/`](hardware/manufacturing/review-candidate/).
- Firmware host tests pass. A clean ESP-IDF 6.1.1 ESP32-C6 target build passes (0x32640-byte image; 80% of the 1 MiB app partition is free); this is a compile check, not device validation. See [`docs/production-readiness.md`](docs/production-readiness.md).
- No board has been fabricated or bench-tested. No compliance or actual light-state feedback is claimed.

## Repository map

| Path | Contents |
| --- | --- |
| [`firmware/`](firmware/) | ESP-IDF application, configuration menu, and host-test suite. |
| [`hardware/kicad/Layout/`](hardware/kicad/Layout/) | Editable schematic, PCB, project settings, local symbols/footprints, and 3D models. Open `Layout.kicad_pro` in KiCad. |
| [`hardware/manufacturing/review-candidate/`](hardware/manufacturing/review-candidate/) | Current Gerbers, Excellon drills, BOMs, placement data, drawings, STEP model, ERC/DRC reports, and SHA-256 manifest. These files are for engineering review, not fabrication release. |
| [`hardware/manufacturing/`](hardware/manufacturing/) | Manufacturing-data guide and historical export notes. |
| [`hardware/flux-export/`](hardware/flux-export/) | Original Flux project export. Its bundled Markdown is a historical source snapshot; the root `docs/` directory describes the current design. |
| [`hardware/exports/`](hardware/exports/) | Earlier rendered models and drawings. Use the review-candidate exports for the current board revision. |
| [`docs/`](docs/) | Current specification, power review, staged bring-up plan, and production-readiness gates. |
| [`scripts/export-kicad-review-candidate.sh`](scripts/export-kicad-review-candidate.sh) | Rebuilds the review-candidate manufacturing and review outputs from the KiCad source. |

## Firmware

Install ESP-IDF v6.1.1 with ESP32-C6 support, then run:

```sh
cd firmware
idf.py set-target esp32c6
idf.py menuconfig
idf.py build
./tests/run_host_tests.sh
```

The default configuration is sensor-only. Network credentials, status token, and HTTPS webhook are configured in `menuconfig`; keep the resulting `sdkconfig` and firmware binary private. Read [`firmware/README.md`](firmware/README.md) before flashing. The status API is plain HTTP and should remain on a trusted, access-controlled LAN.

## PCB review outputs

The project was checked and exported with KiCad 10.0.8. With KiCad CLI installed, reproduce the candidate package by running:

```sh
./scripts/export-kicad-review-candidate.sh
```

The script exits if DRC, connectivity/parity, or ERC error checks fail. ERC warnings are recorded without being hidden. A clean DRC does not establish dielectric strength, creepage, USB impedance, antenna performance, thermal behavior, or product compliance. See [`hardware/manufacturing/README.md`](hardware/manufacturing/README.md) and [`docs/production-readiness.md`](docs/production-readiness.md).

## GitHub

This folder is already a Git repository configured for the project remote. After reviewing the changed files, publish with the existing `main` branch:

```sh
git add -A
git commit -m "Complete PCB review package and readiness docs"
git push origin main
```

Build output, local ESP-IDF configuration, and KiCad session files are excluded from version control. No open-source license has been selected yet.
