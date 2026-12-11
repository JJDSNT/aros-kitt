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
