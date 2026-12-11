# Manufacturing Data

## Current files

The only current board exports are in [`review-candidate/`](review-candidate/). They are generated from `hardware/kicad/Layout/Layout.kicad_pcb` and its paired schematic by [`scripts/export-kicad-review-candidate.sh`](../../scripts/export-kicad-review-candidate.sh).

The folder includes copper, soldermask, paste, silkscreen, and outline Gerbers; separate plated/non-plated Excellon drills and maps; populated/all BOMs; top/bottom placement CSVs; assembly and copper-layer PDFs; schematic PDF; STEP model; DRC/ERC reports; and `SHA256SUMS`.

**These files are for engineering review only. Do not send them for production or mains assembly.** Before manufacturing release, resolve the schematic ERC warnings, complete manual PCB/RF/USB/power/isolation review, agree the final stack-up with the fabricator, and obtain qualified electrical safety review. Regenerate the package only after source changes and review it in an independent Gerber viewer.

## Historical exports

- `odbpp-export/` contains an earlier Flux-generated ODB++ snapshot. It does not represent the current KiCad source.
- `gerber-export-index/` is an old text index and contains no authoritative current Gerbers.
- `hardware/exports/` contains earlier board drawings and models. Use the current review-candidate folder for review of the present source revision.

Do not mix these historical files with the current candidate package.
