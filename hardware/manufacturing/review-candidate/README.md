# PCB Review Candidate — Not for Fabrication

Generated from the current KiCad source with KiCad CLI 10.0.8 on 2026-12-11. These files support engineering review only. **Do not submit them for manufacturing, mains testing, or product assembly.**

## Contents

- `gerbers/`: top, bottom, In1, In2, masks, pastes, silkscreens, and board outline.
- `drill/`: plated and non-plated Excellon drills, maps, and drill summary.
- `BOM-populated.csv` / `BOM-all.csv`: fabrication/assembly parts with references, values, MPNs, manufacturer, datasheet links, DNP, and notes.
- `assembly/positions-top.csv` / `positions-bottom.csv`: centroid output excluding DNP parts.
- `assembly/assembly-drawings.pdf`, `assembly/copper-layer-review.pdf`, `assembly/schematic.pdf`: drawing and review PDFs.
- `models/Layout.step`: current routed board and components.
- `DRC.txt`, `ERC.txt`, `netlist.xml`, `reports/board-stats.txt`, `reports/route-metrics.txt`: design evidence.
- `SHA256SUMS`: integrity hashes for the generated outputs.

## Check results

- KiCad PCB DRC: 0 violations, 0 unconnected pads, 0 footprint/schematic parity errors.
- KiCad schematic ERC: 0 errors. Warnings remain for imported off-grid geometry and unconnected wire endpoints; review `ERC.txt` and the source schematic.
- The board is four-layer, nominal 1.6 mm, and about 160 × 100 mm. The fabricator stack-up has not been selected.
- The USB pair, antenna clearance in the finished product, power margin, creepage/clearance, fuse coordination, thermal behavior, and regulatory compliance are not signed off.

## Regenerate

From the repository root with KiCad CLI 10.0.8 available:

```sh
./scripts/export-kicad-review-candidate.sh
```

See [`../README.md`](../README.md) for manufacturing-data notes and [`../../../README.md`](../../../README.md) for project-level release gates. Any source edit invalidates the previous checksums and output package.
