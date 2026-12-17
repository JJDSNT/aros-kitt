# KITTY on Agents — integration audit and direction

2026-12-16. Owner direction: base KITTY on the native Agents infrastructure
from K3, not only after a standalone conversational architecture has been
completed. This is a source audit and revised delivery plan, not an
implementation or a new native qualification. KITT remains independent.
A subsequent owner refinement on 2026-12-16 makes robust native KITTY the joint Agents/Inference Express reference product and acceptance gate. See [joint Sapience gate](https://github.com/JJDSNT/aros-sapience/blob/main/docs/express-roadmap.md#joint-functional-acceptance), [Agents Express](https://github.com/JJDSNT/aros-agents/blob/main/docs/express-roadmap.md), [Inference Express](https://github.com/JJDSNT/aros-inference/blob/main/docs/roadmap.md#inference-express--kitty-reference-delivery). The [proposed joint execution roadmap](https://github.com/JJDSNT/aros-sapience/blob/main/docs/kitty-express-joint-roadmap.md) refines this direction: KITTY's delivered product consumes Agents' direct native APIs, after J0 closes prior Inference commitments. The owner deferred SE2 and any experimental KITTY AG-UI client outside this Express. Preserve the future interoperability option and prior research, without implementing or qualifying it here.

## Source baseline and observed implementation

- KITT `main` at [dbca63c](https://github.com/JJDSNT/aros-kitt/commit/dbca63c6de0730ac1156cfc64cc7451cb2c08d82);
  actual application on [k3-kitty at 8c9941f](https://github.com/JJDSNT/aros-kitt/tree/8c9941f50c5c6ca80a1e6e7221bc8938e35aa6ca):
  [app/kitty.c](https://github.com/JJDSNT/aros-kitt/blob/8c9941f50c5c6ca80a1e6e7221bc8938e35aa6ca/app/kitty.c),
  Makefile and [current state/evidence](https://github.com/JJDSNT/aros-kitt/blob/8c9941f50c5c6ca80a1e6e7221bc8938e35aa6ca/AI_context/current_state.md).
  KITTY v0 was demonstrated with typed and replayed spoken input on hosted
  x86_64, Qwen2.5 1.5B AVX2, 2 GiB guest (2026-12-13). K1/K2/K3 gates are
  not all closed. The GUI already handles worker messages, conversion
  between UTF-8 and system charset, envelope timing, stop/reset and stale
  generations. Keep this implementation and its evidence as a control.
  Main's older design-stage README is not evidence of absent code.
- Agents `main` at [ef6b426](https://github.com/JJDSNT/aros-agents/tree/ef6b426184361e8543e0585884bab65521dcc9ef):
  [session header](https://github.com/JJDSNT/aros-agents/blob/ef6b426184361e8543e0585884bab65521dcc9ef/include/libraries/agents_session.h),
  [cognitive header](https://github.com/JJDSNT/aros-agents/blob/ef6b426184361e8543e0585884bab65521dcc9ef/include/libraries/agents_cognitive.h),
  [cognition.c](https://github.com/JJDSNT/aros-agents/blob/ef6b426184361e8543e0585884bab65521dcc9ef/src/cognition.c),
  [native streamed session client](https://github.com/JJDSNT/aros-agents/blob/ef6b426184361e8543e0585884bab65521dcc9ef/tests/session/cognitive.c),
  [SE1 A4.4 acceptance](https://github.com/JJDSNT/aros-agents/blob/ef6b426184361e8543e0585884bab65521dcc9ef/docs/se1-a44-storage-proposal.md#86-acceptance-2026-12-14).
  SE1 accepted hosted x86_64 with 34 native regression runs. D3 3.2 / D4
  4.2 include bounded cognitive storage; SE1 session code is a separately
  linked source/object component, not additional agents.library vectors.
- Inference `main` at [805de05](https://github.com/JJDSNT/aros-inference/tree/805de056230212726b24d92fa97ad42a7a6729c9):
  [voice-worker.c](https://github.com/JJDSNT/aros-inference/blob/805de056230212726b24d92fa97ad42a7a6729c9/apps/voice-worker.c),
  [worker protocol](https://github.com/JJDSNT/aros-inference/blob/805de056230212726b24d92fa97ad42a7a6729c9/apps/voice-worker.h),
  [voice client](https://github.com/JJDSNT/aros-inference/blob/805de056230212726b24d92fa97ad42a7a6729c9/apps/voice-client.h),
  [inference SDK](https://github.com/JJDSNT/aros-inference/blob/805de056230212726b24d92fa97ad42a7a6729c9/include/libraries/inference.h),
  [voice/agents cooperation proposal](https://github.com/JJDSNT/aros-inference/blob/805de056230212726b24d92fa97ad42a7a6729c9/docs/voice-agents-integration.md).
  The worker owns its direct GGUF model/session/context, ChatML prompt
  and bounded history, capture/STT, TTS, linguistic segmentation, AHI
  playback, wake and generation identifiers. Its private protocol commands
  currently request complete turns; there is no independent transcribe-only
  or speak-only command to compose externally. The existing voice stack
  must be reused, not replicated in KITTY.

## Recommended ownership

Recognize the current conversational [voice-worker as a reference composition](https://github.com/JJDSNT/aros-inference/blob/main/docs/voice-architecture.md#reference-composition-and-voice-worker-boundary), not as the generic voice service. Its agent-backed evolution coordinates native voice and agent sessions, routes transcripts and responses, and handles correlated interaction/cancellation. Move only duplicated or misplaced provider responsibilities to the relevant existing module; do not replace the current worker by a new voice engine or require a new repository. Preserve the non-agent complete-turn regression path.

Follow the [formal native voice module boundary](https://github.com/JJDSNT/aros-inference/blob/main/docs/voice-architecture.md#formalized-native-voice-module). The existing components are the module foundation; consume their independent perception and speech capabilities directly from KITTY, rather than the mandatory LLM turn in the private voice-worker. Reuse local providers and owner-task contracts; no new separate voice.library dependency.

```text
KITTY GUI (Zune owner task) ── KITT (levels/reset only)
          ↕ bounded native messages: UTF-8, states, envelope, commands
KITTY dialogue controller / reference voice-worker (application-owned worker/task, composition only)
          ├─ direct native D2 + SE1 session → D3 cognition → inference.library (one GGUF model/session)
          ├─ independent native voice module (capture, KWS/VAD, STT, TTS)
          │      └─ AHI playback + own-voice envelope
          └─ scoped native capabilities; optional MCP/Flow later
```

Prefer a small selectable cognition adapter at the current worker's generation
boundary (in coordination with aros-inference/VO12), or an application-owned
controller composed from extracted, reusable voice functions if inspection
shows a cleaner seam. Decide after the text-only probe. Select the agent-backed
path explicitly for KITTY; preserve the non-agent voice-dialogue client as a
standalone control. Do not bolt a second language agent onto the existing
complete-turn worker, load a second GGUF model, or require voice to open Agents
universally. The controller owns one logical conversation, the bounded
transcript/history/prompt presentation policy, and audio lifecycle. Agents
owns execution state, cognitive binding/session, operation events and action
mediation. No automatic long-term memory, tool parser, daemon, or persistence
is implied. SE1 is the foundation of the direct native K3 product. AG-UI experimentation, A2UI, A2A, Flow and Matter are outside this Express. The native controller owns native session/operation handles; the UI consumes bounded correlated events. Do not duplicate history/models. Measure output, event/state consistency, latency, memory, cancellation and fault recovery on the native path.

## Concrete findings and minimum changes to investigate

| Item | Existing mechanisms / missing capability | Proposed resolution and proof |
|---|---|---|
| Native run | `AgentAsyncOpen`, D2 owner-task member, `AgentSessionOpen/Start/TrackOutput/Pump/Next/Complete/Cancel/Release`, `AgentCogOpen/Bind/Submit/Read/Consume/Release`. D3 binding is a distinct member; native session tracks its operation ID. | Reuse the SE1 source object (`scripts/build-session-d3.sh`, `tests/session/cognitive.c`), generated SDK and a maintenance member. Prototype on one owner task before touching GUI/audio. |
| Qwen/ChatML | D3 build pins Inference v4 SDK at `814229f`; `src/cognition.c:start()` sends plain `InfGeneration`. Current voice-worker uses `InfGenerationOptions` with `INF_GENERATION_PARSE_SPECIAL` and opens v6 for ChatML. `AgentCognitiveRequest` has no matching option. | **Confirmed contract gap** for equivalent ChatML behavior. Test direct vs D3 first; if necessary coordinate an opt-in, size/version-checked generation option, preserving the existing v4/default path and negotiating capability/unsupported status. No silent prompt flattening, changes to old binary layouts, or hardcoded Qwen policy in Agents. |
| Conversation | D3 receives copied, bounded prompt fragments, not a ready-made persistent chat or model-agnostic chat-template API. Current worker builds a 4097-byte prompt buffer and trims history. D3 default prompt is 256 bytes / 4 fragments; current limits allow up to 65536 bytes / 64 fragments. | Keep exactly one application history and reuse the prompt policy; size from real workloads and use `AgentCogSize` before open. Keep model/session resident for turns, bounded history and reset; compare pt-BR multi-turn recall and role fidelity against existing direct voice path, test oversized input and reserved markers. |
| Streaming | D3 returns length-delimited pieces which may split UTF-8; SE1 emits counts, not copies. HOLD pauses generation when unacknowledged; default window 1024 bytes/64 pieces. | Copy and validate into bounded UTF-8 buffers, acknowledge only after safe ownership transfer (`AgentSessionAck` + source consumer using `AgentCogConsume`). Handle `AGENT_LOST`/snapshot appropriately, separate display and voice queues; pass ordered text to existing segmenter and TTS. Start with whole final reply for parity before streaming. |
| Voice boundary | Worker owns complete turns, model, history, private IPC and speech helpers; cannot just call `VOICE_TEXT_TURN` on the agent result or it will generate again. `voice-segmenter.h` and `voice-playback.h` already expose bounded pieces/PCM, not stable ABIs. | Retain/reuse the worker's non-generation stages, extract only evidenced shared seams. Send final transcript to the agent once, render only its response, preserve `VOICE_HEARD/REPLY/ENVELOPE/ENVELOPE_MORE` semantics. Compare half-duplex/replay first; retain wake/duplex behavior only when qualified. |
| Ownership and cancellation | Agents session operations are owner-task only; UI is a distinct Zune task. A run can be closing until provider quiescence. Playback may already have had an audible effect. | Pump bounded native signals on controller task, marshal copied events to GUI, never hand private handles across tasks. Correlate UI generation, run, operation and audio generation. Stop rejects late output, cancels run, stops STT/TTS/playback, darkens KITT, discards stale events, drains then releases/reuses resources. GUI reset/quit must not falsely report success before quiescence. |
| Resource profile | Current Inference v6 versus D3-qualified v4; shared backend serialization; historical model admission/expunge problems. D3 model path is direct GGUF; MODELS: convention/managed leases belong to existing Passarela contract. | Prove exact matched SDK/library compatibility, co-resident GGUF/STT/TTS, memory/latency and repeated lifecycle. Keep direct MODELS: path first; optional Passarela resolution later with lease lifetime. No forced RemLibrary/expunge while another owner holds a live open; record and isolate existing defects rather than work around by duplicating runtimes. |
| Actions | D1/D2 observation/action payloads are scalar. D3 produces typed text, not generic structured tool calls. D4 MCP was accepted in a bounded loopback profile; SE1 explicitly leaves D4 tracked operations for later. | K3 demonstrates a deterministic, read-only or reversible local capability with validation/authorization (deny and cancellation controls). Treat model text as untrusted proposals; explicit bounded interpretation and allowlist, never raw shell execution. Use session interrupt/resume where approval is needed; do not equate approval input with authorization. K6 extends MCP/Flow and external actions after contracts are qualified. |

## K3 implementation sequence (acceptance substeps, not new milestones)

1. **K3a: native text probe.** Preserve current KITTY v0 baseline; build the
   match-pinned Agents SDK/SE1 component. Reproduce the existing D3 fixture
   and compare D3 versus native direct Inference with the selected chat
   model and prompt options; test limits, multi-turn context, cancel, reset,
   ownership and cleanup. Resolve only evidenced interface gaps.
2. **K3b: KITTY text agent.** Integrate the chosen controller seam behind the
   existing Zune messages; text input via the direct native Agents session, correlated
   events/results to transcript, no blocking UI, no duplicate model/history.
3. **K3c: voice parity.** Reuse existing STT/TTS/AHI and UI envelope; single
   conversation owner, typed and replay spoken turns, no recursive
   generation, correct explicit stop/reset/quit at every stage. First
   half-duplex, then streaming/duplex if their qualified prerequisites hold.
4. **K3d: minimal authorized action.** Native scoped capability (e.g. query a
   test status or toggle a test-owned flag); proposal, permit/refuse, actual
   result, voice feedback; cancel or deny means no unapproved side effect.
   Human approval where required; no hardware or external service needed.

K4 reuses the wake detector to admit an agent run, never grants authority
from the wake phrase. K5 adds desktop integration. K6 extends the
already-agent-backed product with richer native capabilities, optional
MCP/Flow and qualified external interactions (Matter is an example, not a
gate). SE2 remains a future independent AG-UI milestone; potential experimental KITTY validation is deferred outside native K3 and this Express. Use K3 plus wake/rearm and the necessary desktop interaction from K4/K5 as the joint native Express reference delivery; do not pull unrelated later milestones into the gate.

Acceptance: record exact code revisions, SDK/image, chosen models and
provider versions, limits and effective memory, typed/replay and real
voice evidence separately, time to first text/audio, full turn latency,
UI frame progress, correct UTF-8, output ordering, bounded queues, refusal,
stop/reset/quit and repeated lifecycle; compare to v0. Preserve independent
KITT and standalone voice controls. Hosted x86_64 first per existing owner
priority; m68k, actual LE/BE qualification, limited palettes, physical
microphone and broader platform profiles remain tracked, not silently
accepted. Follow the shared endianness audit for typed buffers/PCM.

The joint gate requires robust integration beyond the K3a–K3d probes, including actual microphone/speaker qualification distinguished from replay and monitor tests, repeated lifecycle and resource/failure recovery. No implementation, build or execution was performed by this audit. Align
branches and local worktrees with the current shared SDK workflow before
development. Reconcile the documentation on `main` with the active
`k3-kitty` branch when resuming; do not discard or rewrite its evidence.
