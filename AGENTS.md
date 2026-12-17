# Development guidance

Before joint KITTY implementation, read the [proposed coordinated Express roadmap](https://github.com/JJDSNT/aros-sapience/blob/main/docs/kitty-express-joint-roadmap.md). J0 (existing Inference commitments) and owner approval precede implementation; KITTY is delivered solely through direct native Agents integration, with SE2 and experimental AG-UI validation deferred outside this Express and KITT remaining independent. Preserve the existing k3-kitty branch evidence and reconcile it with main planning. [Sapience Voice Express](https://github.com/JJDSNT/aros-sapience/blob/main/docs/voice-express-roadmap.md) governs VE6: consume the optional native Agents conversational capability, including voice, without reimplementing the shared dialogue/voice coordinator in KITTY.

Respect the project's existing documentation and scope; follow the [AROS SDK workflow](https://github.com/JJDSNT/aros-sdk/blob/main/WORKFLOW.md) when using shared workspaces.

## Endianness independence (required)

Follow the [shared endianness policy](https://github.com/JJDSNT/aros-sdk/blob/main/POLICY.md#7-endianness-independence). Design portable code for both little-endian and big-endian targets; never implicitly depend on host byte order. Use explicit format/protocol conversions at binary boundaries, preserving existing native ABI semantics. Do not infer big-endian runtime qualification from cross-compilation or host tests.

Retrospective audit: schedule an explicit open work item in the existing tracker or backlog at the next relevant development cycle. Apply the requirement immediately to new or modified code.

Audit focus: audio sample and buffer formats, voice/model data and integration with Inference and Agents. Record exact revisions, configurations, findings, corrective actions, byte-vector/interoperability tests and actual LE/BE qualification or blockers. Preserve approved priorities and Express scope.
