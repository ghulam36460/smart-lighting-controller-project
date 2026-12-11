# SELV Board Bring-Up Plan

**Do not apply mains to this unverified board.** Use only an isolated, current-limited SELV bench source for the steps below. Keep J1 physically disconnected. Low-voltage checks are not isolation qualification or mains approval.

## Preparation

1. Confirm the PCB revision and inspect both sides under magnification. Check component orientation, solder bridges, pad numbers, isolation boundary, USB connector joints, and the TSR 2-2433 pin-1 mark.
2. Leave PS1 unpopulated or positively isolate its secondary output before injecting bench power. Do not back-drive the AC/DC module. Keep USB unplugged and initially disconnect U3.
3. With an ohmmeter, check 5 V-to-ground and 3.3 V-to-ground resistance and look for unintended primary-to-secondary continuity. These checks do not prove reinforced insulation or creepage/clearance compliance.
4. Verify J2 VBUS is not connected to the 5 V rail. Verify the USB shell and CC1/CC2 connections against the schematic before using a host.

## First 5 V and 3.3 V power-up

1. Inject regulated, isolated 5.0 V at a verified secondary-side 5 V/GND point with PS1 isolated, USB disconnected, and U3 disconnected. Start with a conservative current limit; do not raise it blindly if the supply enters current limit.
2. Check the 5 V rail, U1 input, and 3.3 V output. Watch for heating, current limit, oscillation, or unexpected current. The TSR 2-2433 specifies a 4.75 V minimum input; capture voltage at its pins, not only at the bench supply.
3. Scope EN during slow and fast supply ramps, reset assertion/release, and rapid off/on cycles. Record 3.3 V, EN, input current, and reset behavior. Confirm stable power within the ESP32-C6 limits before releasing reset.
4. Check LED1 voltage/current and regulator temperature. Do not infer regulator temperature or power margin from the module data sheet alone.

## USB and boot

1. With SELV power still applied and PS1 isolated, verify the board does not drive USB VBUS. Check both CC pull-downs and D+/D− continuity and isolation from the board power rail.
2. Connect a known data cable in both orientations. Confirm USB Serial/JTAG enumeration without powering through VBUS.
3. Hold SW1 (GPIO9 BOOT), tap SW2 (EN/RESET), wait for EN to rise, then release SW1. Confirm ROM download mode using a non-writing identification command. Check normal reset after releasing BOOT.

## Radar and UART

1. Keep U3 disconnected until 5 V and 3.3 V are stable. Connect the selected LD2410C variant using a current-limited 5 V source.
2. Keep R6 (2 kΩ shunt) DNP. R7 is the 1 kΩ TX series resistor. Scope sensor TX, the ESP32 RX side, sensor OUT, and ground reference. Confirm logic levels and power-off behavior before enabling the UART in firmware.
3. Run the parser against actual normal reports at 256000 baud, 8-N-1. Record framing errors, report cadence, distance/state, and behavior after unplugging or blocking the radar.

## Load, network, and thermal checks

1. Capture peak and average current on both rails during radar start, Wi-Fi association, sustained transmit, webhook retries, and sensor recovery.
2. Scope the IRM-10-5 output and TSR 2-2433 input/output at their pins. Look for startup sag, ripple, overshoot, resets, brownouts, or unstable behavior.
3. Measure converter and surrounding board temperatures at low/high ambient temperatures in the intended enclosure. Confirm all derating and component limits using the selected manufacturer's current data.
4. Test missing Wi-Fi, router loss, DNS/NTP failure, TLS failure, webhook timeout, server error, and recovery. Confirm the receiver sets explicit ON/OFF state rather than toggling.
5. Verify the actual controlled light independently. The firmware's `/status` fields describe desired/delivered software state, not physical lamp feedback.

## Mains release hold

Do not connect J1 to AC. Before any mains test, a qualified engineer must review the isolation barrier and creepage/clearance on all copper layers, board manufacturing construction, fuse coordination and interruption rating, MOV/X2 ratings, enclosure/touch safety, USB/probe isolation, and applicable compliance tests. Mains testing requires an approved lab setup and written disposition of the blockers.

Record every result with board revision, firmware hash/configuration, instrument and probe, test setup, ambient temperature, limits, measured values, and pass/fail decision. Fabrication release remains blocked until the [`production readiness gates`](production-readiness.md) are closed.
