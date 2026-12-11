# Roadmap

The reusable component boundary does not reduce the product objective: deliver KITTY as a native conversational assistant and evolve it toward agentic interaction. All stages are planned, not completed.

| Stage | Deliverable | Completion evidence |
|---|---|---|
| K1 | Reusable native KITT visual component and demo | Native Zune window; deterministic level input; mirrored bars with graded luminosity; representative configurable visual parameters; resize and immediate reset; no AI dependency |
| K2 | Playback-synchronized voice visualization | Known PCM played via AHI; display follows represented voice, not microphone or unrelated audio; interruption clears display |
| K3 | KITTY conversational application | Reuse voice-dialogue capabilities; open multi-turn voice conversation; responsive UI; correct cancellation and history |
| K4 | Hey Kitty wake word | Existing detector reused where feasible; positive and negative examples; wake activation and rearm |
| K5 | Desktop integration | Preferences, compact/expanded views, optional resident/commodity operation, explicit microphone enable/disable and clean shutdown |
| K6 | Agentic evolution | Integrate Agents, MCP and Flow through their existing contracts; demonstrate a permitted task with visible voice feedback |

See [visual design](visual-design.md) for the default preset, proposed configurable parameters and K1 visual validation. Parameter names and ABI remain provisional; playback tuning belongs to K2.

K1 and K2 may proceed independently of unfinished conversational infrastructure. K3 depends on usable end-to-end voice dialogue. Do not redirect inference development or duplicate its features.

Work one bounded objective per session. Qualify the relevant behavior and regressions proportionately; record actual evidence and limitations. Do not freeze public ABI, packaging or driver assumptions before source inspection and prototype evidence. Prefer native C and existing AROS services. No mandatory FFT, web UI, GPU or new system library.
