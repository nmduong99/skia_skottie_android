# Android lifecycle and data review

Source-only bootstrap review, 2026-11-17. This is an inventory of contracts and risks, not a device
audit or authorization to refactor unrelated demos. Governing rules: C4/C6 and ADR-005.

## Execution and identity

| Path | Owner/context | Observed or required semantics | Risk / next evidence |
|---|---|---|---|
| `SkottieGLSurfaceView` commands | UI caller → GLSurfaceView GL queue | `queueEvent` for source/play/seek/release; renderer owns native engine/animation | `setSource` reads/maps stream on caller before queueing; Main IO possible |
| `SkottieGLRenderer` | GL thread/context | Creates/replaces native animation; releases FBO/blit/animation/engine | Context-loss and queued release after pause need device verification |
| Old `SkottieRunner` | HandlerThread `SkottieAnimator` | `runOnGLThread` posts and waits on CountDownLatch | Synchronous caller blocking is legacy debt, not a new-code pattern |
| Runtime v1 at `a46b40d2b3` | Caller-owned GL context | Engine, animation, texture and draw operations stay on GL thread; caller serializes shared-resource mutations | Follow complete threading table in native contract |
| Compose JSON picker | Main + remembered coroutine scope; parsing on IO | JSON/URI selection produces asset list | No request generation guard seen; an older parse can replace newer selection |
| Compose image picker | ActivityResult on UI | Maps returned images against current `imageAssets` | Initiating document/slot identity not captured explicitly; clarify/fix only within relevant task |
| `MediaFragment` loader | Cached executor | Loads MediaStore lists then UI handling | Review cancellation and late callbacks when modifying lifecycle; do not infer safety from executor use |

For new/changed async work, retain the initiating document generation/asset ID, reject results after
replacement/disposal and specify ordering. Loading accepted by a queue is not render completion.

## Resource lifetime

| Resource | Lifecycle invalidation | Data eviction | Terminal release / rebuild |
|---|---|---|---|
| GL engine/context | Surface/context replacement | N/A: engine owns context state | Runtime v1 delete with current context; abandon after loss; recreate from semantic inputs |
| Animation | Owning engine/session ends | Replace JSON deletes/rebuilds old animation | Delete before engine; runtime contract protects later deletes after engine termination |
| Registered fonts | Resources object/session ends | Replace same `fName` entry | Typeface ref-count release; rebuild from provided font bytes |
| Live image slots | Resources/session ends | Replace/remove by asset ID | Retire old image references per runtime contract; borrowed texture never deleted by native owner |
| FBO/blit resources | GL context/surface replacement | Resize replaces geometry-dependent allocations | GL owner releases; do not persist object IDs |
| Picker streams/URIs | Screen/coroutine/process lifetime | New document/images replace selection | Close streams; process restoration and persisted grants not promised |

The host's CPU resource lifetime is job/process-bound and must not inherit Android context owners.
No View, Bitmap owner, EGL context, JNI pointer or coroutine scope is durable semantic document state.

## External entry, storage and privacy inventory

- Source manifests declare two exported launcher Activities and no explicit deep links, receivers,
  services or providers. Library manifests have no declared components. Merged dependency manifests
  remain unverified.
- Demo apps declare legacy storage plus media-image/selected-visual-media/audio permissions.
  Permission callbacks and picker grants are UI ownership; no durable grant policy is established.
- MediaStore queries and URI-to-file-path utilities exist. No Room/DataStore/SharedPreferences or
  network API implementation was found in the inspected overlay app/library source search.
  That bounded search does not prove the entire upstream/vendor tree has no network/storage code.
- `app` permits backup and contains template backup/data-extraction XML without meaningful
  include/exclude policy; Compose demo also permits backup. Durable editing, restore and retention
  requirements are unknown and must be decided if persistence work is requested.
- Native/host logs can contain document text or parse fragments. Use synthetic fixtures for retained
  evidence; preserve required diagnostic fields without adding incidental raw customer-data logging.
- No broad Play/privacy audit is claimed. Host execution must read only job-authorized assets and
  write within the chosen output directory; dependency downloading belongs to build bootstrap.
