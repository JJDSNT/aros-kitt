# Zune/MUI implementation references for KITT

Scope: support K1 and capture reusable development knowledge. This is not a new roadmap stage, a Zune skill, or a commitment to additional class dependencies. See [architecture](architecture.md) and [roadmap](roadmap.md).

## Source inventory

Source inspection at AROS revision `46131605b7f7486c4e1c0d9811fd2b01402404b6`.

| Class | Reference | Relevance |
|---|---|---|
| Waveform.mcc | [source](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/waveform/waveform.c), [header](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/waveform/waveform.h), [module configuration](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/waveform/waveform.conf), [API documentation](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/waveform/MCC_Waveform.doc), [build](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/waveform/mmakefile.src) | Area subclass, instance state, visibility-aware redraw, bounded input ownership, GUI-task contract |
| Busy.mcc | [source](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/busy/busy.c) | Application input handlers, periodic redraw and lifecycle |
| Lamp.mcc | [source](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/classes/zune/lamp/lamp.c) | Pen ownership, LED intensity and drawing |
| Levelmeter.mui | [source](https://github.com/aros-development-team/AROS/blob/46131605b7f7486c4e1c0d9811fd2b01402404b6/workbench/libs/muimaster/classes/levelmeter.c) | Segmented rendering, full versus partial redraw, pen lifecycle; internal Numeric-derived class, not a required dependency |

Additional candidates from preliminary research (not audited here): Flexgroup, SlideSwitch, Graph, PrefsWindow, PrefsEditor, TextEditor, NList and Rawimage. Evaluate only when needed for KITTY; do not add dependencies in K1.

## Concrete findings

- Waveform stores instance state through INST_DATA, calls superclass construction first, guards redraw by visibility, and sets visibility only after successful superclass Show. It accepts signed PCM but retains only a bounded envelope (4096 bins), not the caller pointer. Failed allocation preserves previous data. Its API explicitly requires calls from the owning Application task. KITT should instead consume normalized presentation levels per its existing architecture; do not import waveform processing.
- Waveform Draw calls the superclass, checks drawing flags and RastPort, uses inner geometry, rejects invalid dimensions and redraws background for update-only drawing. This is a useful external-class reference.
- Busy uses MUIM_Application_AddInputHandler and RemInputHandler. Its source explicitly documents a Show path that can register a timer despite superclass failure. Do not copy that behavior: register only after success, track registration and remove exactly once. Prefer no internal timer unless K1 animation actually needs one.
- Lamp uses MUI_ObtainPen/MUI_ReleasePen and ObtainBestPen/ReleasePen. Preserve matching ownership pairs, handle acquisition failure and release before render context disappears. Test palette-limited screens.
- Levelmeter uses RectFill, separate full/update redraw paths and setup/cleanup pen management. Study geometry and segment transitions, not its private muimaster dependencies.
- Waveform's build uses %build_module with modtype=mcc and a .conf file; this establishes an in-tree precedent, not proof that the independent SDK build works.

## Upstream evolution: Waveform 1.1 (PR #2667)

[AROS PR #2667](https://github.com/aros-development-team/AROS/pull/2667), by cyberman, was open when inspected on 2026-12-11. It proposes version 1.1 while preserving existing public method and attribute IDs.

- SetEnvelope accepts up to 4096 precomputed min/max WORD pairs, validates input, copies it and retains no caller pointer. Invalid input or allocation failure preserves previous state. This reinforces the separation of signal processing from presentation.
- Origin and Scale select a bin-based viewport; Position and selection endpoints remain normalized to the full signal (0..65535). Bounds and integer products are explicitly constrained for 32-bit arithmetic.
- SelStart, SelEnd and opt-in RangeSelect extend the interaction contract without replacing legacy point selection. Drag cancellation covers visibility, activation, input and signal/viewport changes.
- The public header, private state, module configuration, implementation and API documentation evolve together. The new public method message uses STACKED fields; verify the SDK's ABI conventions when defining KITT messages.
- The author reports pc-i386 QEMU tests for legacy loading, envelope copying/rejection, viewport bounds, reverse drag, cancellation, reopening, resizing and notifications. No independent KITT or m68k validation is implied.

For KITT, retain the existing normalized presentation contract and use this PR as a reference for API evolution, bounded ownership, event lifecycle and portable geometry. Do not add waveform editing, viewport selection or a Waveform dependency to K1. The roadmap remains unchanged.

## K1 implications

Retain Area-derived design and existing visual contract. Start with a minimal native demo and deterministic input. Evaluate embedded class versus external MCC using actual SDK evidence before freezing ABI. No audio, inference or agent dependency. Use public SDK interfaces; validate external availability of helpers used by in-tree classes. Check identifier allocation and license terms before publishing public headers or reusing code. Waveform source carries MIT notice; other source licenses must be checked separately before copying.

## Evidence and limitations

Waveform implementation and build were retrieved; public header/config/documentation were located and selected excerpts inspected. Busy, Lamp and Levelmeter source files were retrieved and relevant lifecycle/rendering symbols inspected, not exhaustively audited. No code copied, builds run or runtime tests performed. Independent packaging, public identifier allocation and low-depth rendering remain to be validated.
