# KITT / KITTY

A native voice representation component and conversational assistant for AROS, inspired by the iconic voice modulator of Knight Rider.

**KITT** is the reusable visual component. **KITTY** is the assistant that uses it, named in homage to the AROS mascot. Both belong to the AROS Sapience ecosystem.

## Vision

Bring natural voice interaction to AROS: wake-word activation, speech recognition, conversational generation, speech synthesis, interruption and eventually agentic actions. KITT can also be embedded in unrelated voice-enabled applications without requiring Sapience.

The central red, mirrored three-column display responds exclusively to the represented entity's own speech during playback. It remains dark during listening, recognition and reasoning. Other states may have separate indicators.

## Status

K1 in progress. A first embedded Zune class and demo run on hosted AROS x86_64 (true colour), with pixel readback checks; temporal response, limited palettes, m68k and external MCC packaging are still open. See [current state](AI_context/current_state.md). The existing [inference project](https://github.com/JJDSNT/aros-inference) is the functional foundation; this project does not replace or duplicate it.

## Build and check

```sh
make check          # host geometry check, then the on-target check and demo in Xvfb
make all            # .kitt-build/kitt-demo and .kitt-build/kitt-check
```

The compiler and SDK come from `~/aros-sdk/hosted-x86_64/current` (override `AROS_SDK`). `xvfb-run` and ImageMagick `import` are needed for the hosted runs.

## Documentation

- [Architecture](docs/architecture.md)
- [Visual design](docs/visual-design.md)
- [Audio synchronization](docs/audio-sync.md)
- [Research references](docs/research.md)
- [Roadmap K1–K6](docs/roadmap.md)

Independent fan-inspired project; no affiliation with the television franchise. Use original artwork and sounds. Licensing of new code and third-party assets must be settled before distribution.
