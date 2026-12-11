# Completion Handoff

## Work completed in the current repository state

- Replaced the earlier undersized 5 V source and linear regulator with a Mean Well IRM-10-5 5 V/2 A AC/DC module and TRACO TSR 2-2433 3.3 V/2 A buck regulator.
- Updated the radar TX network to a 1 kΩ series resistor and marked the 2 kΩ shunt DNP.
- Replaced the component references with numbered KiCad designators and synchronized the schematic, board, unconnected-pad names, local symbol library, and BOM fields.
- Completed outer-layer signal routing on the four-layer board, preserved inner ground planes, refilled copper, and passed KiCad DRC with zero violations, unconnected pads, and footprint/parity errors.
- Generated current schematic/assembly PDFs, Gerbers, PTH/NPTH drill outputs, placement data, BOMs, STEP model, DRC/ERC reports, and checksums under `hardware/manufacturing/review-candidate/`.
- Passed a clean ESP-IDF v6.1.1 ESP32-C6 target build (0x32640-byte image; 80% app partition free) and reran the ASan/UBSan host suite.
- Updated root project documentation to describe the current board and to identify engineering and physical release gates.

## Work still required

1. Review and resolve the schematic's ERC warnings, especially the 11 unconnected wire endpoints. Do not mask them by changing ERC severity.
2. Manually review all routes, copper/clearance, USB differential pair geometry, antenna clearance, regulator/power paths, and the isolation boundary. DRC is not a safety review.
3. Confirm the selected fabricator stack-up and recalculate any controlled-impedance traces. Review the candidate Gerbers and drills in an independent viewer before release.
4. Keep the clean ESP-IDF v6.1.1 target build and host regression tests in release automation; run physical firmware failure/recovery checks.
5. Fabricate a low-voltage prototype and follow `selv-board-bring-up-plan.md`; record actual rail, USB, UART, RF, thermal, and light-automation evidence.
6. Obtain qualified mains safety/compliance review. Keep AC disconnected until it is complete.

## Repository workflow

Open `hardware/kicad/Layout/Layout.kicad_pro` in KiCad. Regenerate the current review package with `scripts/export-kicad-review-candidate.sh`. The output is intentionally named `review-candidate` and is not a production-release package. The current project has no selected license.
