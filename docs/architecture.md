# Architecture

## Boundaries

KITT: reusable native presentation component, independent of inference, microphone capture, networking, conversation history and playback ownership. Multiple instances must be possible. Each instance represents one explicitly selected voice stream.

KITTY: reference assistant application, responsible for the user dialogue, bounded transcript/history and prompt policy, wake word, preferences, audio routing and cancellation coordination. From K3, use Agents for native agent identity, execution, cognitive binding, session/run events and mediated actions. Reuse the existing voice-dialogue worker and services where practical; extract shared logic only when justified. A single controller owns the conversation; do not keep duplicate models or histories.

Sapience: inference, agents, MCP and flow capabilities remain in their respective projects. No new AI runtime is required for KITT.

## Proposed implementation

C and Zune/BOOPSI are the initial native target. Start with a reusable Area-derived class and evaluate static embedding versus an external MCC (e.g. Kitt.mcc) before fixing a public ABI. Keep rendering independent of the audio backend. Candidate methods: Setup, AskMinMax, Draw, Show/Hide and Cleanup. Verify against actual SDK and source.

A small presentation contract accepts normalized level, active/idle state and reset. A separate audio adapter converts the represented voice's playback timeline to levels. No global mixer or microphone input by default. No mandatory dependency on AHI or inference in the visual class itself.

GUI updates belong to the Zune task. Workers publish bounded/coalesced state via Exec messages/signals; no drawing, blocking or allocation in real-time audio callbacks. Use generation identifiers to discard stale events after interruption or stream replacement. Define message ownership and shutdown order before implementation.

The application may provide compact and expanded views, with transcript and settings optional. Resident operation and commodity integration are application features, not class responsibilities.

## Integration

See [Sapience](https://github.com/JJDSNT/aros-sapience), [inference](https://github.com/JJDSNT/aros-inference), [agents](https://github.com/JJDSNT/aros-agents), [MCP](https://github.com/JJDSNT/aros-mcp) and [Flow](https://github.com/JJDSNT/aros-flow). The existing `k3-kitty` application is a Zune client of the Inference voice worker. The next direction is native Agents integration in K3; keep KITT independent and the existing standalone voice path working. The [source audit and K3 integration plan](agents-integration.md) identifies the current contract gaps, owner-task/message boundaries and validation steps. AG-UI and other interoperability protocols remain optional. The agent-backed integration has not yet been implemented or qualified.
