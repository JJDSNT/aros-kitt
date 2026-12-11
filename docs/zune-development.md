# Zune development notes

Living engineering record for KITT, not a standalone skill or additional roadmap. See [source references](zune-classes.md). Distinguish source-observed behavior, proposed practices and runtime-validated results.

## K1 workflow

1. Verify the actual SDK and target ABI. Compile a minimal Area-derived custom class and native demo; compare embedded and external MCC packaging before fixing public ABI.
2. Define instance-owned state and a minimal normalized presentation contract. Use native pointer-sized IPTR for BOOPSI returns and pointer-bearing tags, typed message structures and SDK dispatcher conventions. Check public identifier allocation before release.
3. Implement construction/disposal and Setup/Cleanup with paired resource ownership and failure rollback. Show/Hide govern visible activity; only activate after successful superclass Show. Never draw from audio callbacks or worker tasks.
4. Negotiate minimum/default/maximum dimensions through AskMinMax and superclass. Draw through MUIM_Draw using valid inner geometry, native RastPort, drawing flags and background restoration. Request MUI_Redraw from the application task. Keep state independent of visibility.
5. Begin with native integer geometry and rectangle drawing. Acquire and release pens with matching APIs; define graceful fallback on limited palettes. Evaluate native buffering and measure before adding private buffers.
6. Use deterministic level input in the demo. Coalesce changes; avoid unnecessary redraws. If animation requires a timer, pair Application input-handler registration/removal and suspend it when hidden.
7. Document the public API, ownership, task affinity, ranges, errors and installation requirements once validated.

## Validation checklist (pending)

- Native build and class creation on hosted x86-64 and m68k.
- Deterministic mirrored segment geometry, reset and boundary levels.
- Independent instances; resize to minimum and larger dimensions.
- Hide/show and close/reopen; state changes while hidden.
- Repeated setup/cleanup and creation/disposal; failed resource acquisition.
- ECS/AGA or other limited-palette screens, plus true-color screen.
- No audio, AI or network dependency in the visual class.
- If external packaging is chosen: install/load/unload and SDK-only consumer build.
- Record exact target, SDK revision, commands, observed results and limitations.

## Knowledge capture

For each verified pattern record the source revision and symbol, rationale, minimal example, target ABI and test evidence. Record mistakes and rejected approaches as well. A future Zune skill may draw on these records but is explicitly outside current scope.

Status: source-informed plan only. No K1 implementation, build or runtime result is claimed by this document. Existing architecture and K1–K6 roadmap remain unchanged.
