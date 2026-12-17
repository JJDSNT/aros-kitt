# Roadmap

The reusable component boundary does not reduce the product objective: deliver KITTY as a native agent-backed conversational assistant. KITT remains independent. K1 and the K3 voice-client seed have implementation/evidence on `k3-kitty`; the stage gates are not yet closed. See the [Agents integration audit and direction](agents-integration.md) (2026-12-16) for the source baseline, confirmed gaps and substeps.

| Stage | Deliverable | Completion evidence |
|---|---|---|
| K1 | Reusable native KITT visual component and demo | Native Zune window; deterministic level input; mirrored bars with graded luminosity; representative configurable visual parameters; resize and immediate reset; no AI dependency |
| K2 | Playback-synchronized voice visualization | Known PCM played via AHI; display follows represented voice, not microphone or unrelated audio; interruption clears display |
| K3 | Agent-backed KITTY conversational application | Native Agents D2/D3 + SE1 text probe; integrate existing KITTY controller and voice-dialogue capabilities; multi-turn text/voice, one history/model, responsive UI, streaming/cancellation and correct cleanup; demonstrate one scoped native authorized capability with denial control |
| K4 | Hey Kitty wake word | Existing detector reused where feasible; positive and negative examples; wake activation of the existing agent session and rearm; wake word grants no action authority |
| K5 | Desktop integration | Preferences, compact/expanded views, optional resident/commodity operation, explicit microphone enable/disable and clean shutdown |
| K6 | Extended agentic capabilities | Extend the already-agent-backed KITTY with qualified native and optional MCP/Flow capabilities through existing contracts; demonstrate a permitted task with visible voice feedback |

See [visual design](visual-design.md) for the default preset, proposed configurable parameters and K1 visual validation. Parameter names and ABI remain provisional; playback tuning belongs to K2.

K1 and K2 may proceed independently of unfinished conversational infrastructure. K3a–K3d follow the [integration plan](agents-integration.md#k3-implementation-sequence-acceptance-substeps-not-new-milestones): native text probe and compatibility, KITTY text integration, voice parity, minimal authorized action. Voice parity depends on usable end-to-end voice dialogue. Keep the existing KITTY v0 and standalone voice path as regression controls; reuse rather than duplicate their functionality. No AG-UI, A2UI, A2A, MCP or Flow requirement for K3; the revised coordinated Agents/Inference Express objective is robust KITTY, as defined in the [joint acceptance gate](https://github.com/JJDSNT/aros-sapience/blob/main/docs/express-roadmap.md#joint-functional-acceptance). K3 plus wake/rearm and required desktop interaction are the end-to-end reference delivery; remaining K4/K5/K6 scope stays on the roadmap. Reconcile `main` and `k3-kitty` before implementation without discarding branch evidence.

Work one bounded objective per session. Qualify the relevant behavior and regressions proportionately; record actual evidence and limitations. Do not freeze public ABI, packaging or driver assumptions before source inspection and prototype evidence. Prefer native C and existing AROS services. No mandatory FFT, web UI, GPU or new system library.
