# Repository agent entry

At the start of every session, read in this order:

1. [docs/wmotion/STATE_SNAPSHOT.md](docs/wmotion/STATE_SNAPSHOT.md)
2. [docs/wmotion/DOC_ROUTING.md](docs/wmotion/DOC_ROUTING.md)
3. [docs/wmotion/AGENT_CONTRACT.md](docs/wmotion/AGENT_CONTRACT.md)

Then read only the focused documents selected by routing. Do not preread
`docs/wmotion/SESSION_LOG.md` unless chronology is needed. Templates under `docs/wmotion/agents/templates/`
are bootstrap inputs, not the day-to-day project contract.

This is a full Skia fork with a first-party overlay. Preserve upstream-owned sources and
unrelated work. Fork documentation lives in `docs/wmotion/`; other `docs/` content belongs to
upstream. The accepted product overlay remains `skottie_player/`; the host tool belongs
in `skottie_player/wskottie_render_tool/` with its own GN root. The primary development checkout
is `host-render-tool` on m160. Read the snapshot for accepted artifact identities, the retained
foundation bundle and archived m151 outputs before using build commands.
