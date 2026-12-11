# Production Readiness

**Release state: engineering prototype; not approved for manufacture or mains connection.** Local source checks are documented here. They are not a safety certification, manufacturing approval, or device validation.

## Verified work

| Area | Current result | Evidence and limit |
| --- | --- | --- |
| ESP32-C6 firmware | Firmware starter is implemented; clean ESP-IDF v6.1.1 ESP32-C6 target build passes. | Host tests cover radar parsing, presence policy, delivery retry/reconnect, and status-token authorization. Image size is 0x32640 bytes with 80% of the 1 MiB app partition free. A successful compile does not prove device behavior. |
| Radar UART parser | Implemented and host-tested. | LD2410C normal reports at 256000 baud, 8-N-1. The physical UART levels, wiring, and sensor timing are unverified. |
| Presence policy | Implemented and host-tested. | Presence requests ON; OFF is requested after 30 seconds without presence. Staleness is tracked separately. |
| Network delivery | Implemented in source. | HTTPS webhook with CA verification, time synchronization, retries, and reconnect resync. A real endpoint and lamp response have not been tested. |
| KiCad schematic | ERC completed with KiCad 10.0.8. | Zero ERC errors; 152 warnings remain: 141 `endpoint_off_grid` and 11 `unconnected_wire_endpoint` messages. Inspect the full report and schematic before release. |
| KiCad PCB | Four-layer board routing is complete. | KiCad 10.0.8 DRC reports zero violations, zero unconnected pads, and zero footprint/schematic parity errors. This is a geometric/electrical CAD check, not a design or safety sign-off. |
| Manufacturing package | Generated from the current KiCad source. | [`hardware/manufacturing/review-candidate/`](../hardware/manufacturing/review-candidate/) contains Gerbers, drill files, populated/all BOMs, placement data, drawings, STEP, reports, and checksums. It is marked review candidate and must not be sent for production. |
| Physical hardware | Not verified. | No fabricated assembly, bench measurements, RF range tests, or light automation tests are recorded. |

## Current hardware baseline

- Four copper layers, nominal 1.6 mm board thickness, approximately 160 × 100 mm board outline. Confirm the final laminate, copper, dielectric spacing, and thickness with the selected fabricator before impedance or safety calculations.
- `PS1`: Mean Well IRM-10-5 isolated 5 V, 2 A AC/DC module. `U1`: TRACO TSR 2-2433 3.3 V, 2 A non-isolated buck regulator. The regulator datasheet specifies 4.75 V minimum input, so the 5 V source tolerance, ripple, startup, and load transients leave limited margin that must be measured. See the [IRM-10 data](https://www.meanwell.com/Upload/PDF/IRM-10/IRM-10-SPEC.PDF) and [TSR 2-2433 data](https://www.tracopower.com/sites/default/files/products/datasheets/tsr2_datasheet.pdf).
- `U2`: ESP32-C6-WROOM-1-N4. Its antenna region and enclosure clearance still need review against Espressif’s [ESP32-C6 layout guide](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c6/pcb-layout-design.html).
- `U3`: HLK-LD2410C presence radar. Its TX is treated as 3.3 V logic. `R7` is the 1 kΩ series resistor; `R6` is a 2 kΩ shunt marked DNP.
- `J2`: GCT USB4105-GF-A USB-C connector. USB VBUS is not used as a board power input. The USB pair still needs impedance and length review against the [Espressif USB guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c6/pcb-layout-design.html#usb).
- AC-side components include `J1`, `F1`, `MOV1`, `C3`, and `PS1`. Component ratings, fuse coordination, isolation, clearances, enclosure, and applicable product standards have not been independently reviewed.
- There is no relay, triac, SSR, or other direct load switching. Software delivery success is not evidence that a light actually changed state.

## PCB work and remaining layout review

Routing uses F.Cu and B.Cu for signals and keeps In1.Cu/In2.Cu as ground planes. The route was generated with a KiCad-compatible autorouter and imported back into KiCad; the [FreeRouting project](https://github.com/freerouting/freerouting/releases) itself advises users to verify imported routing in the originating EDA tool. KiCad DRC and parity checks now pass.

The USB pair is not signed off. The current route metrics are approximately 24.67 mm for D+ and 27.65 mm for D−, a 2.98 mm difference; D− has two layer transitions while D+ has none. No field-solver calculation or impedance coupon has been run. Espressif calls for a 90 Ω ±10% differential pair, equal routing lengths, and as few transitions as possible. Select a fabricator stack-up, calculate the trace geometry, then re-route or tune and measure as required.

The current board rule area does not establish the recommended 15 mm antenna clearance in the finished enclosure. Review the module antenna edge, all copper and components, nearby USB/UART, mounting hardware, plastics, and final enclosure; then test throughput and range in the assembled product. Change the outline or enclosure if the required clearance cannot be met.

The board uses nominal 1.6 mm stackup values, but the final manufacturer dielectric and copper schedule is not selected. Confirm it before using controlled-impedance claims or final Gerbers. Inspect the full copper, silkscreen, drill, soldermask, solder-paste, and assembly drawings in a separate engineering review.

## Electrical and power gates

1. Confirm the IRM-10-5 output tolerance, derating, ripple, and temperature in the intended enclosure. Its nominal 5 V rail feeds the TSR 2-2433, which specifies 4.75 V minimum input. Scope the TSR input and 3.3 V output through startup, Wi-Fi transmit bursts, radar startup, and low/high temperature conditions.
2. Measure 5 V and 3.3 V peak/average loads under the actual firmware and radar. Check converter temperature, reset behavior, brownouts, transient response, capacitor effective values under bias, and startup after short power interruptions.
3. Verify LD2410C TX/RX signal levels and power-off behavior. Confirm reliable 256 kbaud UART at the ESP32 pins with a scope or logic analyzer. Keep `R6` DNP unless a measured and datasheet-backed need changes.
4. Inspect the USB-C pin map, CC pull-downs, VBUS isolation, ESD exposure, pair geometry, and both cable orientations with a current-limited SELV-powered board.
5. Have a qualified engineer review AC mains protection, fuse I²t and interrupt rating, MOV/X2 ratings, creepage/clearance, isolation construction, touch protection, enclosure, and applicable compliance tests. Do not energize mains before written review and approved lab setup.

## Firmware and system gates

- The clean ESP-IDF v6.1.1 ESP32-C6 build has passed in the `espressif/idf:v6.1.1` container. Re-run it in CI/release builds and retain the log; run `./firmware/tests/run_host_tests.sh` as a separate host regression suite.
- Exercise missing Wi-Fi, router loss, DNS/time failure, TLS rejection, webhook timeout, server error, sensor disconnect, malformed reports, reset, and recovery on the physical board.
- Keep the HTTP `/status` endpoint on a trusted LAN; bearer tokens sent over HTTP can be observed by local network participants. Do not forward the port to the internet.
- Verify the external endpoint implements idempotent set-state operations. Independently observe the actual lamp. `light_on` and `last_delivered` are software desired/delivery states, not physical light feedback.
- Zigbee control, Bluetooth provisioning, dimming/RGB, direct load switching, and OTA are not implemented.

## Release checklist

1. Resolve the schematic ERC warnings and inspect all 11 reported unconnected wire endpoints.
2. Complete human review of all PCB routing, antenna region, isolation geometry, USB routing, power widths, and fabricator stack-up.
3. Close the power, UART, USB, surge, fuse, and enclosure gates with calculations and measurements.
4. Regenerate exports from the approved source and verify the Gerber/drill set with an independent viewer and the chosen fabricator.
5. Fabricate a low-voltage prototype; record rail, reset, USB, radar, RF, thermal, and webhook/lamp test evidence by board revision.
6. Complete qualified electrical safety and product compliance review before mains testing or production.

Until every applicable gate has evidence and an engineering owner’s approval, keep the output folder labelled `review-candidate` and do not market or ship the project as production-ready.
