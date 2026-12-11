# Visual design

A black panel with three red segmented columns, mirrored around the horizontal centerline. The central column has greater excursion than the side columns. Use original procedural geometry, not copied franchise assets.

The display is an avatar of the speaking entity, not a generic audio analyzer.

| State | Voice display |
|---|---|
| Waiting / listening | Dark |
| Recognition / reasoning | Dark |
| Speaking | Follows the entity's own playback envelope |
| Silence within speech | Falls toward dark |
| Interrupted / ended / error | Reset to dark |

Separate small status indicators may show listening, processing or connectivity. No simulated speech animation during reasoning. No microphone-driven bars.

Start with a shared amplitude envelope and symmetric quantization. Segment count, attack/release, color and refresh cadence are design parameters to tune against real playback, not fixed compatibility contracts. A compact window emphasizes the modulator; expanded mode may expose transcript and controls. Support resizing and native screen color constraints; avoid mandatory GPU rendering.

## Parametric modulator

The default preset is KITT-inspired: three red segmented columns on black, equal lateral columns with less excursion than the center, and symmetric expansion/contraction around the horizontal centerline. A shared normalized amplitude is sufficient for the initial design; no FFT, textures, shaders or GPU are required.

Visual fidelity depends on intermediate segment luminosity, not merely on/off LEDs. Use a spatial intensity transition near the illuminated boundary, with configurable residual unlit brightness. Distinguish this from temporal attack/release and optional luminous persistence. Reset must clear speech activity immediately, regardless of persistence. Exact proportions and response curves remain subject to comparison with visual references and native playback.

Expose reusable visual parameters at class level, with sensible defaults so a consumer need only supply amplitude. Candidate attributes (names, types, ranges and IDs provisional until prototype/ABI validation):

| Candidate | Purpose |
|---|---|
| MUIA_Kitt_Level | Normalized presentation amplitude |
| MUIA_Kitt_Color | Base illuminated color |
| MUIA_Kitt_Segments | Segment count, with explicit counting convention |
| MUIA_Kitt_SideRatio | Lateral excursion relative to center |
| MUIA_Kitt_Gradient | Spatial transition width/intensity profile; zero permits binary display |
| MUIA_Kitt_Persistence | Optional temporal afterglow |
| MUIA_Kitt_Attack / MUIA_Kitt_Decay | Temporal rise/fall response |
| MUIA_Kitt_Spacing | Segment spacing |
| MUIA_Kitt_Mirror | Symmetric expansion around centerline versus directional fill |
| Additional candidates | Palette intensity steps, unlit brightness and relative column widths |

These are presentation controls, not audio processing or application preferences. KITTY may expose and persist them separately. Keep configuration and state per instance; validate ranges and geometry on resize. Prefer bounded integer/fixed-point calculations and a small discrete palette (for example six intensity steps), with graceful degradation on limited-color ECS/AGA screens. Acquire/release native pens with matching ownership rules; avoid per-frame allocation. Use application-task updates and visibility-aware redraw; if temporal effects need a timer, suspend it when hidden and clean up reliably.

K1 should demonstrate the default mirrored design, intermediate luminosity and representative configurable geometry/color/gradient settings with deterministic input. Compare binary and graded modes, test independent instances, resize, zero/full amplitude and immediate reset. Temporal response should be demonstrable with synthetic input; playback calibration belongs to K2. Do not freeze public ABI or promise exact replica fidelity before prototype evidence.
