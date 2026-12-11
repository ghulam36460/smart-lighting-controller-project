# Low-Voltage Simulation and Power Assessment

## Executed ngspice runs
Schematic netlist and component properties inspected. These are isolated models, not board or vendor macromodels.

- **EN:** 10 kΩ pull-up, 1 µF to GND, reset open, no pin loading; ideal 3.3 V rail with 1 µs rise. From ramp onset: 0.825 V at 2.87732 ms, 2.475 V at 13.8634 ms, 2.085937 V at 10 ms. Results unchanged at displayed precision at 10/5 µs maximum steps. EN thresholds at nominal rail are 0.25/0.75 × VDD; real startup must satisfy ≥50 µs rail stabilization and ≥50 µs reset-low.[^flux:cite:src_md_aed9b80f6f3caee0][^flux:cite:src_md_95a09e4019604151] Nominal time constant 10 ms; real rail ramp and effective capacitance not modeled.
- **Power LED:** 3.3 V and actual 1 kΩ series resistor; fixed-drop assumptions 1.9/2.1/2.4 V give 1.4/1.2/0.9 mA respectively. LED datasheet inaccessible; not a guaranteed current or brightness range.
- **Radar TX:** 1 kΩ top, 2 kΩ bottom, assumed 10 pF receiver, ideal 5 ns input edges. Radar specifies nominal 3.3 V I/O and 256 kbaud.[^flux:cite:src_page_8_the_module_io_output_level_is_3_3v_the_de_da2a17886c] IO5 settles to 2.200 V, also at bit center; rise time 15.2445/15.2471 ns at 0.5/0.25 ns maximum steps (0.017% difference). **Fails guaranteed VIH by 275 mV** at 3.3 V MCU supply, despite fast edges.[^flux:cite:src_md_aed9b80f6f3caee0] Proposed: remove shunt and use direct/series link after verifying the exact radar variant's output levels and power-off behavior, or use a buffer with verified thresholds and power-off isolation.

## Datasheet-based power budget and conditional LDO calculations (not SPICE)

HLK-PM01: 600 mA at 5 V nominal; full-load voltage 4.8–5.2 V.[^flux:cite:src_md_6a0bbe23fa1976e3][^flux:cite:src_md_cf18b9ee0597965c] Ripple ≤100 mVpp under specified test conditions, not measured on this design.[^flux:cite:src_page_6_tr_td_output_ripple_and_noise_br_mvp_p_td_608e441a85]

| Input | Sleep / example receive / TX overlap |
|---|---|
| ESP32 at 3.3 V | 0.007 / 82 / 382 mA; RX/TX are datasheet peak examples, not application averages; 382 mA at 100% TX duty test, actual burst length unknown.[^flux:cite:src_md_4762346d4b1ecfb5][^flux:cite:src_md_e9f607575672f0b8] |
| LED | 1.2 mA modeled continuously; up to 1.4 mA in simulated cases |
| Radar at 5 V | 79 mA operating average, even while ESP sleeps if radar remains on; measured peak 129.8 mA, not a guaranteed maximum. Manufacturer recommends supply capacity >200 mA.[^flux:cite:src_page_17_performance_and_electrical_parameters_an_c1f9ec3476] |
| AMS1117 ground current | 10 mA assumed for screening, not verified |
| Total at 5 V | ≈90.2 / 172.2 / 523.2 mA; peak example uses 1.4 mA LED. ≈76.8 mA nameplate reserve (1.15×), before hot derating or startup. |

ESP recommended source capacity is ≥500 mA.[^flux:cite:src_md_ca39236639ad8386] Reserving 500 mA for the ESP and >200 mA for radar plus LED and assumed LDO current requires >711 mA; **600 mA source does not cover the combined design allocations**. Verify hot enclosed load and startup; proposed power fix is an appropriately sized isolated 5 V source and/or a 3.3 V buck. Example: at 4.8 V and assumed 85% efficiency, 501.4 mA at 3.3 V reflects ≈406 mA before radar, still >606 mA with 200 mA radar allocation; do not assume a buck alone resolves it.

- **Actual installed design values:** 5 V: 100 µF C_5V_BULK (CL31A107MQHNNNE), 10 µF C_LDO_IN (CL21A106KPFNNNE), 100 nF C_5V_HF (CL05B104KP5NNNC), nominal sum 110.1 µF. 3.3 V: C_LDO_OUT and C_MCU_BULK each 22 µF (CL21A226MQQNNNE), C_MCU_HF 100 nF (CL05B104KP5NNNC), nominal sum 44.1 µF, all ceramic. Verify effective C at DC bias, ESR and placement. HLK calls for 100–220 µF aluminum electrolytic in its output-filter recommendation; installed ceramic is not equivalent by nominal value alone.[^flux:cite:src_page_12_tr_td_c2_filter_capacitor_td_td_output_r_fc2a1e6733]
- **Dropout:** conservative screen at 4.75 V (4.8 V minus assumed centered 50 mV ripple) gives 1.45 V gross headroom. With assumed 1.3 V dropout, only 0.15 V remains before routing/transients; fails a 0.30 V reserve target. Exact dropout and fixed-part load/current requirements unresolved. Do not count this as a verified pass.
- **Load/thermal:** screen with P ≈ (5.2−3.3) × Iout + 5.2 × 0.010: ≈0.21 W RX example, 0.78 W sustained TX example, 1.00 W at 501.4 mA allocation. For assumed 50 °C ambient and 125 °C junction target, sustained TX requires effective θJA ≤96 °C/W; at 100 °C/W the estimate is 128 °C. This is a steady-state sensitivity, not an actual PCB thermal model or a burst temperature. Verify exact part current/thermal limits, copper attached to the VOUT tab, enclosure ambient and measured temperature; prefer a buck if dissipation is excessive.
- **Stability hold:** AMS1117 output-cap ESR and minimum effective capacitance not verified; don't conclude stability from nominal 44.1 µF. Use the exact regulator's approved cap network or a ceramic-stable replacement and confirm with scoped load steps.

Pending: source exact AMS1117 ratings, stability network and LED characteristics, confirm MLCC biased C, measure startup/ripple/load steps/thermal and radar logic. No hardware tests or design edits performed.