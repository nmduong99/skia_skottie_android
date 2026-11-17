# Sample job outputs

Deliverable 6: what `wmotion-render` writes for the contract's sample jobs, produced by the build
recorded in [HOST_TOOL_NOTES.md](../HOST_TOOL_NOTES.md) with the font fixture in
`tests/fixtures/fonts/`.

| Folder | Job |
|---|---|
| `product-card/`, `product-launch/`, `collection/`, `film-fashion/` | `job-<name>.json`: frames at scale 0.25, contact sheets, layer list |
| `film-fashion-numbers/` | `job-film-fashion-numbers.json`: all 540 frames, numbers only |
| `measure/` | `job-measure.json` |

The `frames/NNNN.png` files the reports name were written and then left out of the repository to
keep it small; the sheets show the same frames. `timings` describe the build machine.
