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

## Validation checklist (hosted x86_64 true colour done 2026-12-13; m68k, limited palette and MCC packaging pending)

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

## Runtime-validated patterns (hosted x86_64, 2026-12-13)

- `MUI_CreateCustomClass(NULL, MUIC_Area, NULL, size, dispatcher)` with `BOOPSI_DISPATCHER` builds and links with the central GCC 10.5 pair; `-Wno-pointer-sign` is needed with `-Werror` because SDK prototypes take `CONST_STRPTR`/`ClassID`.
- `MUIA_FillArea, FALSE` in `OM_NEW` and filling the inner box in `MUIM_Draw` avoids a background flash; Draw distinguishes `MADF_DRAWOBJECT` from `MADF_DRAWUPDATE` and keeps the last drawn steps to redraw only changed segments.
- Zune's `MUI_Redraw` returns without drawing when the object lacks `MADF_CANDRAW` (source `workbench/libs/muimaster/mui_redraw.c` at `37ec9a91d0`), so `OM_SET` can call it while hidden or closed; the check confirmed no drawing while hidden and correct state after show.
- `ReadRGBPixel` (cybergraphics) on the window RastPort gives a deterministic on-target rendering check without screenshots.
- `CheckMark()` is behind `MUI_OBSOLETE` in the AROS SDK; use `MUI_MakeObject(MUIO_Checkmark, NULL)`.
- Calling an input handler's `ihn_Method` passes only the method ID, so `MUIM_Application_ReturnID` cannot be used there; the demo paces its envelope in the main loop instead.
- Opening and disposing a small Zune application loses about 432 bytes per cycle on hosted, the same with plain `Rectangle` objects; measure against such a control before attributing a loss to a class.

Status: an embedded K1 class and demo exist and pass the checks in [current state](../AI_context/current_state.md). The items still open there remain open. Existing architecture and K1–K6 roadmap remain unchanged.
