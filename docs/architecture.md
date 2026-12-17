# Architecture

## Boundaries

KITT: reusable native presentation component, independent of inference, microphone capture, networking, conversation history and playback ownership. Multiple instances must be possible. Each instance represents one explicitly selected voice stream.

KITTY: reference assistant and consumer of the optional native Agents conversational capability, including voice. Under [Sapience Voice Express](https://github.com/JJDSNT/aros-sapience/blob/main/docs/voice-express-roadmap.md) (VE6), it owns user interaction, preferences, explicit microphone/authorization choices, product-specific presentation and correlated UI event handling. Agents owns reusable conversation, history, turn coordination and cognitive/Voice provider binding. Voice owns audio/recognition/synthesis/playback; KITTY does not directly coordinate STT, LLM or TTS, load another GGUF or retain a divergent prompt history. The independent KITT presentation class receives only the selected playback envelope and state.

Preserve the existing [voice-worker](https://github.com/JJDSNT/aros-inference/blob/main/docs/voice-architecture.md#reference-composition-and-voice-worker-boundary) and KITTY v0 as reference/standalone regression controls. Their implementation informs VE1–VE5 shared seams; the new native KITTY path consumes the Agents capability, not a new per-client voice worker. A UI bridge may marshal bounded events across tasks; it is not the generic dialogue engine. SE2 and AG-UI experiments remain deferred.

Sapience: inference, agents, MCP and flow capabilities remain in their respective projects. No new AI runtime is required for KITT.

## Proposed implementation

C and Zune/BOOPSI are the initial native target. Start with a reusable Area-derived class and evaluate static embedding versus an external MCC (e.g. Kitt.mcc) before fixing a public ABI. Keep rendering independent of the audio backend. Candidate methods: Setup, AskMinMax, Draw, Show/Hide and Cleanup. Verify against actual SDK and source.

A small presentation contract accepts normalized level, active/idle state and reset. A separate audio adapter converts the represented voice's playback timeline to levels. No global mixer or microphone input by default. No mandatory dependency on AHI or inference in the visual class itself.

GUI updates belong to the Zune task. Workers publish bounded/coalesced state via Exec messages/signals; no drawing, blocking or allocation in real-time audio callbacks. Use generation identifiers to discard stale events after interruption or stream replacement. Define message ownership and shutdown order before implementation.

The application may provide compact and expanded views, with transcript and settings optional. Resident operation and commodity integration are application features, not class responsibilities.

## Integration

See [Sapience](https://github.com/JJDSNT/aros-sapience), [inference](https://github.com/JJDSNT/aros-inference), [agents](https://github.com/JJDSNT/aros-agents), [MCP](https://github.com/JJDSNT/aros-mcp) and [Flow](https://github.com/JJDSNT/aros-flow). The existing `k3-kitty` application is a Zune client of the Inference voice worker. The next direction is native Agents integration in K3; keep KITT independent and the existing standalone voice path working. The [source audit and K3 integration plan](agents-integration.md) identifies the current contract gaps, owner-task/message boundaries and validation steps. The [joint roadmap proposal](https://github.com/JJDSNT/aros-sapience/blob/main/docs/kitty-express-joint-roadmap.md) records direct native integration as KITTY's sole product delivery for this Express; defer experimental AG-UI consumption and SE2 qualification to a later intervention. Independent conformance remains necessary for SE2; A2UI, A2A and other interoperability protocols remain optional. Preserve the distinction from Inference OpenAI-compatible serving. Await J0 and owner approval before new joint implementation. The agent-backed integration has not yet been implemented or qualified.
