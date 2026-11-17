# Repository agent entry

At the start of every session, read in this order:

1. [docs/STATE_SNAPSHOT.md](docs/STATE_SNAPSHOT.md)
2. [docs/DOC_ROUTING.md](docs/DOC_ROUTING.md)
3. [docs/AGENT_CONTRACT.md](docs/AGENT_CONTRACT.md)

Then read only the focused documents selected by routing. Do not preread
`docs/SESSION_LOG.md` unless chronology is needed. Templates under `docs/agents/templates/`
are bootstrap inputs, not the day-to-day project contract.

This is a full Skia fork with a first-party overlay. Preserve upstream-owned sources and
unrelated work. The accepted product overlay remains `skottie_player/`; the host tool belongs
in `skottie_player/wskottie_render_tool/` with its own GN root. Read the snapshot before using
build commands: the working checkout and the locally available runtime baseline differ.
