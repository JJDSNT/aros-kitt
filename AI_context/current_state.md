# Current state

Updated 2026-12-13.

## K1: reusable KITT visual component (in progress, hosted x86_64 demonstrated)

An embedded Zune Area subclass (`src/kitt.c`) draws the three mirrored segmented columns from a normalized level (0..65535). Geometry, intensity steps and palette are pure integer code (`src/kitt-geometry.c`), shared by the class and a host check. A demo (`demo/kitt-demo.c`) drives one instance from a slider or a deterministic synthetic envelope and exposes the presentation parameters live.

Provisional class contract (private tag range, not allocated, ABI not frozen): `MUIA_Kitt_Level`, `Color`, `Segments`, `SideRatio`, `Gradient`, `Spacing`, `ColumnGap`, `Unlit`, `Mirror`, diagnostic `Redraws`, and `MUIM_Kitt_Reset`. Segments count per column; mirrored mode rounds an even count up to the next odd one. Six intensity steps from the unlit residual to the full colour; gradient 0 gives a binary display. Pens are obtained with `ObtainBestPen` in Setup and released in Cleanup; colour changes swap them. A level change redraws only the segments whose step changed. The class has no timer: the consumer paces updates.

### Evidence (executed 2026-12-13)

Pair `~/aros-sdk/hosted-x86_64/2026-12-10-gcc10.5` (`current`), compiler `gcc/bin/x86_64-aros-gcc` sha256 `f6f0b7ec…`, guest kernel `8243593a…`, Xvfb 24-bit. `make check`:

| Control | Result |
|---|---|
| Host geometry: monotonic levels, mirror symmetry, sides never above centre, binary vs graded, full/zero ratios, layout inside the area and non-overlapping at minimum and larger sizes, palette, clamping | pass |
| On target, pixels read back with `ReadRGBPixel` at every segment centre and between columns, two instances (graded red; binary blue, 9 segments, side ratio 100), 8 levels each | pass |
| Partial update: same level draws nothing; a small change draws 2 segments; the other instance is not redrawn | pass |
| `MUIM_Kitt_Reset` dark at once, without event processing | pass |
| Resize to 640x480 and to the minimum (14x30 per instance) | pass |
| Directional fill, 8 segments, binary, other colour/spacing/gap/unlit; mirrored 16 → 17 | pass |
| Level changed while hidden draws nothing; correct after show | pass |
| Window closed, level changed, reopened | pass |
| 40 create/open/close/dispose cycles | KITT 17280 bytes, plain rectangles 17280 bytes: the loss is Zune/Intuition's, not the class's |
| Demo with the synthetic envelope, 6 s | pass; frames in the evidence folder |

Raw logs and screen captures: `AI_context/evidence/k1-2026-12-13/`.

### Not yet done for K1

- Temporal response (attack, decay, persistence) with synthetic input; reset must still clear at once.
- Limited-palette screens (ECS/AGA, 8-bit) and m68k builds; only hosted x86_64 true colour was run.
- Embedded class versus external `Kitt.mcc`: only the embedded form exists.
- Tag ID allocation and the public header are provisional.
- Visual tuning against references.

K2 (playback-synchronized levels) has not started.
