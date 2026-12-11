# Production Readiness

**Release status: not production-ready. Do not connect this prototype to mains or treat its light state as confirmed physical feedback.** A production release requires completed design checks, a fabricated board, lab results, and an electrical safety review.

## Feature status

| Feature | Status | Evidence / remaining gate |
| --- | --- | --- |
| ESP32-C6 firmware starter | Implemented; target build verified | GitHub Actions built the default ESP32-C6 firmware configuration with ESP-IDF 6.1.1 on commit `49d12dc`. This is a compile check, not a device test. |
| Radar UART communication | Implemented in source | UART1, 256000 baud, GPIO4/GPIO5. Physical signal levels and framing are unverified. |
| Basic radar parser | Implemented and host-tested | `firmware/tests/run_host_tests.sh` passes with ASan/UBSan. |
| Presence-based ON/OFF logic | Implemented and host-tested | Modes 1-3 request ON; stale/clear presence requests OFF after 30 seconds. |
| Wi-Fi connection and reconnect | Implemented in source | IP-loss/reconnect path compiles. Router and device failure tests remain. |
| HTTP status endpoint | Implemented with bearer token | A token is required when Wi-Fi starts. Endpoint is HTTP and must remain on an access-controlled LAN. |
| Webhook communication | HTTPS-only in source; target build verified | Root CA verification, SNTP time sync, retry backoff, and reconnect resync compile. A real HTTPS endpoint test remains. |
| KiCad schematic | Available | ERC has not been run. |
| PCB component placement | Available | Placement and footprints are in the KiCad source. |
| Complete PCB routing | Incomplete | Static scan of the current KiCad PCB source found zero track-segment records; the board still needs routing. |
| ERC and DRC | Not verified | KiCad CLI is not installed in this environment. Run both in KiCad after routing. |
| Ground/power routing and antenna keepout | Not verified | Requires a completed routed board and rule-based review. |
| Hardware testing | Not verified | No fabricated board or bench measurements are available. |
| Actual light control | Not verified | Firmware only calls an external webhook; successful HTTP delivery is not proof the light changed. |
| Native Zigbee, Bluetooth provisioning, dimming/RGB, direct relay/triac, OTA | Not implemented | These remain outside the current firmware. |

## Phase 1 — PCB completion

**Status: routing and design-rule checks are outstanding.** Complete routing in KiCad or a compatible EDA workflow. Then run and resolve ERC and DRC, check copper clearances on every layer, verify return paths and power widths, and confirm the ESP32-C6 antenna keepout against the module and board guidance. The ODB++ export and rendered drawings are not substitutes for a clean DRC report. Generate fresh fabrication and assembly outputs only from the reviewed final board.

## Phase 2 — Power and interface engineering

**Status: unresolved electrical design issues.** The existing assessment identifies that the 600 mA 5 V module allocation does not cover the combined conservative ESP32 and radar allocations, the AMS1117 may dissipate excessive heat under Wi-Fi load, and the radar TX divider predicts about 2.20 V at ESP32 RX versus the documented 2.475 V high-level threshold. Verify exact installed parts and module variant, select and calculate replacements, update the schematic and PCB, then repeat power, logic-level, and thermal analysis. USB/external power separation and primary-to-secondary insulation still require review and measurement. No mains testing is supported by the current project evidence.

## Phase 3 — Firmware verification

**Status: host logic tests and CI target build pass; device tests pending.** The repeatable host suite covers parser recovery, presence policy, reconnect resynchronization, and bearer-token matching. GitHub Actions passed the default ESP32-C6 build with ESP-IDF 6.1.1 on commit `49d12dc`; the output image was 0x32640 bytes in a 1 MiB app partition. Webhook delivery rejects plain HTTP URLs, enables CA-bundle verification, waits for SNTP time, retries with bounded backoff, and resends desired state after reconnect. Before production use, test failure and recovery paths on-device, confirm HTTPS certificate and clock behavior, and review memory/stack use. The status endpoint uses HTTP; keep it on a trusted LAN or place a TLS proxy in front of it.

## Phase 4 — Hardware validation

**Status: not started; requires fabricated hardware and lab equipment.** Follow the staged low-voltage plan in [`selv-board-bring-up-plan.md`](selv-board-bring-up-plan.md): power rails and reset, USB/boot behavior, radar UART and presence, load transients, and thermal checks. Test the HTTPS endpoint with an idempotent set-state action and verify the controlled light independently. Record instrument, setup, limits, measured results, and board revision. A qualified engineer must review mains isolation, creepage/clearance, fuse/protection, enclosure, touch safety, and applicable compliance requirements before any mains energization.

## Release criteria

Do not call the design production-ready until the routed KiCad revision passes ERC/DRC, power and signal issues are closed with calculations and measurements, fabrication files match that revision, target firmware build and regression tests pass, low-voltage hardware tests are recorded, the real light endpoint is verified, and a qualified electrical safety/compliance review is complete.
