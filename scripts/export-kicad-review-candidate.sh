#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CLI="${KICAD_CLI:-kicad-cli}"
PROJECT="$ROOT/hardware/kicad/Layout"
OUT="$ROOT/hardware/manufacturing/review-candidate"

mkdir -p "$OUT/gerbers" "$OUT/drill" "$OUT/assembly" "$OUT/reports" "$OUT/models"

"$CLI" pcb drc --schematic-parity --refill-zones --exit-code-violations \
  -o "$OUT/DRC.txt" "$PROJECT/Layout.kicad_pcb"
"$CLI" sch erc --severity-all -o "$OUT/ERC.txt" "$PROJECT/Layout.kicad_sch"
"$CLI" sch export bom --exclude-dnp \
  --fields 'Reference,Value,Footprint,Manufacturer,MPN,Datasheet,DNP,Role Details' \
  --labels 'Reference,Value,Footprint,Manufacturer,MPN,Datasheet,DNP,Notes' \
  --sort-field Reference -o "$OUT/BOM-populated.csv" "$PROJECT/Layout.kicad_sch"
"$CLI" sch export bom \
  --fields 'Reference,Value,Footprint,Manufacturer,MPN,Datasheet,DNP,Role Details' \
  --labels 'Reference,Value,Footprint,Manufacturer,MPN,Datasheet,DNP,Notes' \
  --sort-field Reference -o "$OUT/BOM-all.csv" "$PROJECT/Layout.kicad_sch"
"$CLI" sch export netlist -o "$OUT/netlist.xml" "$PROJECT/Layout.kicad_sch"

"$CLI" pcb export gerbers --board-plot-params --check-zones \
  --layers 'F.Cu,In1.Cu,In2.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts' \
  --output "$OUT/gerbers" "$PROJECT/Layout.kicad_pcb"
"$CLI" pcb export drill --drill-origin plot --excellon-units mm \
  --excellon-separate-th --generate-map --generate-report \
  --report-path "$OUT/drill/drill-report.txt" \
  --output "$OUT/drill" "$PROJECT/Layout.kicad_pcb"
"$CLI" pcb export pos --format csv --units mm --side front \
  --use-drill-file-origin --exclude-dnp --output "$OUT/assembly/positions-top.csv" \
  "$PROJECT/Layout.kicad_pcb"
"$CLI" pcb export pos --format csv --units mm --side back \
  --use-drill-file-origin --exclude-dnp --output "$OUT/assembly/positions-bottom.csv" \
  "$PROJECT/Layout.kicad_pcb"
"$CLI" pcb export pdf --layers 'F.Fab,B.Fab,Edge.Cuts' --mode-multipage \
  --check-zones --output "$OUT/assembly/assembly-drawings.pdf" "$PROJECT/Layout.kicad_pcb"
"$CLI" pcb export pdf \
  --layers 'F.Cu,In1.Cu,In2.Cu,B.Cu,F.Mask,B.Mask,F.Paste,B.Paste,F.SilkS,B.SilkS,Edge.Cuts' \
  --mode-multipage --check-zones --output "$OUT/assembly/copper-layer-review.pdf" \
  "$PROJECT/Layout.kicad_pcb"
"$CLI" sch export pdf --black-and-white \
  --output "$OUT/assembly/schematic.pdf" "$PROJECT/Layout.kicad_sch"
"$CLI" pcb export stats --format report --units mm \
  --output "$OUT/reports/board-stats.txt" "$PROJECT/Layout.kicad_pcb"
if python3 -c 'import pcbnew' >/dev/null 2>&1; then
  python3 "$ROOT/scripts/report-kicad-route-metrics.py"
else
  rm -f "$OUT/reports/route-metrics.txt"
  printf '%s\n' 'Not generated: install the KiCad pcbnew Python bindings or run the export in the official KiCad container.' > "$OUT/reports/route-metrics.txt"
fi
"$CLI" pcb export step --include-tracks --include-pads --include-zones \
  --include-inner-copper --output "$OUT/models/Layout.step" "$PROJECT/Layout.kicad_pcb"

if ! grep -Fq '** Found 0 DRC violations **' "$OUT/DRC.txt" || \
   ! grep -Fq '** Found 0 unconnected pads **' "$OUT/DRC.txt" || \
   ! grep -Fq '** Found 0 Footprint errors **' "$OUT/DRC.txt"; then
  echo 'DRC, connectivity, or schematic parity gate failed; candidate outputs must not be released.' >&2
  exit 1
fi
if ! grep -q 'Errors 0' "$OUT/ERC.txt"; then
  echo 'ERC errors found; candidate outputs must not be released.' >&2
  exit 1
fi

(
  cd "$OUT"
  find BOM-all.csv BOM-populated.csv DRC.txt ERC.txt netlist.xml gerbers drill assembly models reports \
    -type f -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS
)
