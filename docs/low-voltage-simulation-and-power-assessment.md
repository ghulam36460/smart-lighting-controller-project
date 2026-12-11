# Low-Voltage Simulation and Power Assessment

## Current scope

This note describes the current KiCad design. The earlier HLK-PM01/AMS1117 divider calculations are superseded by the IRM-10-5, TSR 2-2433, and updated UART interface. No board-level SPICE model, thermal model, or hardware measurement has been run against this current revision.

## Current power path

`PS1` is a nominal 5 V, 2 A Mean Well IRM-10-5 isolated AC/DC module. `U1` is a TRACO TSR 2-2433 non-isolated switching regulator. Its specified input range is 4.75–36 V; its 3.3 V output is rated to 2 A. Manufacturer documentation says it has an internal input filter and does not generally require external capacitors. The board still includes C5 (10 µF) at its input and C6 (22 µF) at its output; check their effective capacitance and the rail response in the assembled layout. See the [IRM-10 specification](https://www.meanwell.com/Upload/PDF/IRM-10/IRM-10-SPEC.PDF) and the [TSR 2 datasheet](https://www.tracopower.com/sites/default/files/products/datasheets/tsr2_datasheet.pdf).

The IRM-10-5 nominal output is only 0.25 V above the TSR 2-2433 minimum input. This nominal margin does not account for source tolerance, ripple, wiring drop, startup, temperature derating, or load transients. Scope U1 VIN and the 3.3 V rail while Wi-Fi transmits, the radar starts, and load changes occur. Record reset and brownout behavior.

### Nameplate power screen (not a load test)

At the TSR 2-2433 rated output, 3.3 V × 2 A = 6.6 W. Using its 91% typical efficiency gives an estimated 7.25 W input, or about 1.45 A from 5 V. Adding a conservative 0.20 A sensor supply allocation produces about 1.65 A at 5 V before other loads and transient margin. This is below the 2 A nameplate output of PS1, but it is not proof of adequate power: regulator efficiency is typical, the radar figure is a supply-capacity allowance rather than a measured load, and AC/DC derating and the final enclosure are not modeled.

Measure the board’s peak and average 5 V/3.3 V currents with actual firmware, Wi-Fi traffic, radar, and cold/hot starts. Confirm the selected IRM-10-5 variant and its derating curve. Stop if the source approaches current limit, either rail leaves the component limits, the ESP resets, or either converter heats unexpectedly.

## UART electrical interface

The current circuit has R7 = 1 kΩ in series between LD2410C TX and ESP32-C6 RX. R6 = 2 kΩ is a shunt marked DNP. This avoids the old 1 kΩ/2 kΩ divider that produced a predicted 2.20 V high level under an assumed 3.3 V radar output. The LD2410C is treated as 3.3 V logic in this design, but the exact module revision, power-off behavior, and signal thresholds have not been measured. Scope both ends of R7 and verify 256000 baud framing before normal use. Keep R6 unpopulated unless a verified electrical need requires a different interface.

## Other low-voltage items

- C1 is the 100 µF 5 V rail reservoir; its effective capacitance at bias, startup behavior, ripple, and temperature must be measured. It is a ceramic part, not an aluminum electrolytic substitution claim.
- C5/C6 are local input/output reservoirs around U1; the TSR datasheet permits capacitive load up to its specified limit, but board stability and transient quality still need measurement.
- C7/C8 decouple the ESP32-C6 3.3 V rail. Verify placement and local return paths against the current Espressif module layout recommendations.
- R4 and C4 form the EN reset network (10 kΩ and 1 µF). Its nominal RC time constant is 10 ms. This arithmetic does not verify rail-ramp, reset-threshold, repeated power-cycle, or brownout behavior.
- LED current and GPIO levels depend on actual component bins and rail voltage; measure them during bring-up.
- USB VBUS is not intended to feed the board’s 5 V rail. Confirm the isolation with a multimeter before connecting a host while powered from a bench source.

## Required measurements

1. With PS1 unpopulated, inject current-limited isolated 5 V at the verified secondary rail. Check 5 V, U1 input, 3.3 V, EN, and current during startup and reset.
2. Reconnect the radar with controlled power. Measure its startup and operating current, UART TX high/low levels, UART framing, and OUT logic level.
3. Exercise sustained and burst Wi-Fi transmissions while capturing 5 V/3.3 V droop, reset behavior, and converter temperature.
4. Repeat over the specified operating input and temperature range after the intended enclosure and fabricator stack-up are chosen.
5. Record instrument model, calibration status, probe setup, sample rate/bandwidth, ambient temperature, firmware/configuration, board revision, and pass limits.

These tests are low-voltage only. A separate qualified mains isolation and compliance review is required before connecting AC.
