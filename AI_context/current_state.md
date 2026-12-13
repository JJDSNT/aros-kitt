# Current state

Updated 2026-12-13.

Priority (owner, 2026-12-13): functional KITTY on hosted x86_64 first. m68k qualification and visual refinements come later; this is ordering, not reduced scope.

SDK: `~/aros-sdk/hosted-x86_64/current` = `2026-12-12-37ec9a91d0-image` since 2026-12-13. K1 checks re-run on it: pass, 40-cycle loss 17600 bytes (KITT) vs 17616 (plain rectangles).

## KITTY v0: voice assistant client (hosted x86_64, executed 2026-12-13)

`app/kitty.c` is a Zune client of the aros-inference voice worker (`apps/voice-client.c`, built from `$(INFERENCE)`; `make kitty` records the inference revision). Window: KITT display, state line, transcript, text entry, Send/Talk/Stop/Reset. Worker events drive it: `READY`, `STATE`, `HEARD` (transcript of a spoken turn), `REPLY`, `ENVELOPE` (one byte per 20 ms of synthesized speech, sent before playback), `TURN_DONE`, `STOPPED`/`RESET_DONE`, `EXIT`. During `PLAYING` a 40 ms `timer.device` frame indexes the envelope by elapsed time, normalized to its peak; any other state darkens the display. Events of an ended generation are dropped.

Text: the worker and model use UTF-8; AROS text, fonts and keyboard use the user's 8-bit charset. KITTY converts at its boundary with `codesets.library` (fallback ISO-8859-1), mapping foreign characters; typed text goes back to UTF-8.

Evidence (`AI_context/evidence/k3-kitty-2026-12-13/`), aros-inference `make check-hosted-x86_64-kitty` with `KITTY_BINARY`, `INFERENCE_LLAMA_SIMD=avx2`, `INFERENCE_DIALOGUE_MODEL=qwen15-ptbr` (Qwen2.5 1.5B, 2 GiB guest): pass. Typed turn and replayed spoken turn (heard "meu nome é helena e mal em recife"), envelope 135–136 windows, 61–63 display frames, displayed reply equals its Latin-1 conversion, worker exit 0 and expunged. Screens show accents and the display lit while speaking.

Limits: the scalar 0.5B profile in a 1 GiB guest is admitted but fails to load (`INF_NO_MEMORY`, controlled) because llama.cpp allocates ~22 MB before the weights from the same block; recorded in aros-inference. Envelope-to-audio latency offset is not measured; physical microphone not tested; Stop in each stage from the GUI and multi-turn interactive use not yet automated.

## K1: reusable KITT visual component (in progress, hosted x86_64 demonstrated)

An embedded Zune Area subclass (`src/kitt.c`) draws the three mirrored segmented columns from a normalized level (0..65535). Geometry, intensity steps and palette are pure integer code (`src/kitt-geometry.c`), shared by the class and a host check. A demo (`demo/kitt-demo.c`) drives one instance from a slider or a deterministic synthetic envelope and exposes the presentation parameters live.

Provisional class contract (private tag range, not allocated, ABI not frozen): `MUIA_Kitt_Level`, `Color`, `Segments`, `SideRatio`, `Gradient`, `Spacing`, `ColumnGap`, `Unlit`, `Mirror`, diagnostic `Redraws`, and `MUIM_Kitt_Reset`. Segments count per column; mirrored mode rounds an even count up to the next odd one. Six intensity steps from the unlit residual to the full colour; gradient 0 gives a binary display. Pens are obtained with `ObtainBestPen` in Setup and released in Cleanup; colour changes swap them. A level change redraws only the segments whose step changed. The class has no timer: the consumer paces updates.

### Evidence (executed 2026-12-13)

Pair `~/aros-sdk/hosted-x86_64/2026-12-10-gcc10.5` (then `current`, since removed), compiler `gcc/bin/x86_64-aros-gcc` sha256 `f6f0b7ec…`, guest kernel `8243593a…`, Xvfb 24-bit. `make check`:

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

## K3 seed: KITTY v0 on the voice worker (in progress)

`app/kitty.c` is a Zune window on the aros-inference voice worker (inference voice roadmap step 4): KITT display, state line, transcript, text input, Send, Talk, Stop and Reset. The worker owns the model, history and audio; KITTY starts `PROGDIR:voice-worker` through `voice-client.c` from aros-inference (source contract, not ABI; `make` records the inference revision in `.kitt-build/kitty.inference-revision`). Events of an ended session generation are ignored. Close or Ctrl-C stops the turn, quits the worker and waits for it.

K2 path: the worker sends `VOICE_ENVELOPE` (mean absolute amplitude per 20 ms of the reply's PCM) before `PLAYING`; KITTY maps the time since `PLAYING` (timer.device, 40 ms frames, optional `LATENCY` offset) to it, normalized to the reply's peak, and resets at any other state, turn end, stop, reset or quit. No sample-accurate alignment is claimed; AHI mixer latency is not measured yet. `VOICE_HEARD` carries the transcript of a listen turn.

The worker events are on aros-inference branch `kitty-worker-events`; the integration check `make check-hosted-x86_64-kitty KITTY_BINARY=...` there runs a typed and a replayed spoken turn. Built, not yet run in AROS: waiting for the SDK pair qualification matrix to free the inference build.
