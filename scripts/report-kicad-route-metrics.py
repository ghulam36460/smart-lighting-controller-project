#!/usr/bin/env python3
"""Write per-net track lengths and via counts for the current KiCad PCB."""

from collections import Counter
from pathlib import Path

import pcbnew

ROOT = Path(__file__).resolve().parent.parent
BOARD_FILE = ROOT / "hardware/kicad/Layout/Layout.kicad_pcb"
OUT_FILE = ROOT / "hardware/manufacturing/review-candidate/reports/route-metrics.txt"
BOARD = pcbnew.LoadBoard(str(BOARD_FILE))

lengths = Counter()
vias = Counter()
layers = Counter()
items = list(BOARD.GetTracks())
for item in items:
    net = item.GetNetname()
    layer = BOARD.GetLayerName(item.GetLayer())
    if isinstance(item, pcbnew.PCB_VIA):
        vias[net] += 1
    else:
        distance = item.GetLength() / 1_000_000
        lengths[net] += distance
        layers[(net, layer)] += distance

box = BOARD.GetBoardEdgesBoundingBox()
text = [
    "KiCad PCB route metrics",
    f"Source: {BOARD_FILE.relative_to(ROOT)}",
    f"Board outline: {box.GetWidth() / 1_000_000:.2f} x {box.GetHeight() / 1_000_000:.2f} mm",
    f"Board thickness: {BOARD.GetDesignSettings().GetBoardThickness() / 1_000_000:.2f} mm",
    f"Track objects: {len(items)}; vias: {sum(vias.values())}",
    "",
    "Net | total routed track length (mm) | vias | copper layers",
    "--- | ---: | ---: | ---",
]
for net in ("USB_D_P", "USB_D_N", "5V", "GND", "3V3", "RADAR_RX_ESP_TX", "RADAR_TX_ESP_RX"):
    layer_parts = [
        f"{layer} {distance:.2f}"
        for (net_name, layer), distance in sorted(layers.items())
        if net_name == net
    ]
    text.append(
        f"{net} | {lengths[net]:.2f} | {vias[net]} | "
        + (", ".join(layer_parts) if layer_parts else "plane/none")
    )
if lengths["USB_D_P"] and lengths["USB_D_N"]:
    text.extend(
        [
            "",
            f"USB pair length difference: {abs(lengths['USB_D_P'] - lengths['USB_D_N']):.2f} mm.",
            "This is a screening metric only. It does not measure differential impedance or prove USB compliance.",
        ]
    )

OUT_FILE.parent.mkdir(parents=True, exist_ok=True)
OUT_FILE.write_text("\n".join(text) + "\n", encoding="utf-8")
