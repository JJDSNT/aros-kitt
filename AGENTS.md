# Development instructions

Read README, docs/architecture.md, docs/roadmap.md, docs/visual-design.md, docs/zune-development.md and AI_context/current_state.md before work. Work one bounded roadmap objective per session (K1–K6). The inference project (aros-inference) is the functional foundation for voice; do not duplicate or redirect it.

Prefer native C and existing AROS services. The KITT class has no audio, inference, network or agent dependency. Do not freeze public ABI, tag IDs or packaging before prototype evidence. Distinguish source findings, host checks and actual AROS execution; record the exact SDK pair, commands, results and limitations in AI_context/.

## AROS toolchains, SDKs and shared workspaces

AROS toolchains, SDKs and working rules live in `~/aros-sdk` (own git repository). Follow `~/aros-sdk/POLICY.md` and `~/aros-sdk/WORKFLOW.md`; read and update `~/aros-sdk/WORKSPACES.md` before creating, switching, building in, testing with or deleting any AROS worktree, build, image or shared host resource. Work only in directories your agent owns.
