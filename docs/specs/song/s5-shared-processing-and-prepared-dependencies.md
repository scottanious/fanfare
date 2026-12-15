# S5. Shared processing and prepared dependencies

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

- Resolver inputs MUST distinguish the song's reference, its authored override and fallback values, and the currently available external preset. Build and apply share the same resolved dependency state for a commit. Missing dependencies use the documented fallback or mark the song degraded. Keep unresolved references usable for later relink.
- Updating a shared preset is an explicit write at that preset. A song save MUST preserve the reference and local exceptions. Resolving room FX MUST retain original song master FX, so saving under a particular Stage Setup does not transfer the room chain into every song.
- Preload reuse MUST consider the file revision and any dependencies actually included in the warm plan. Dependencies intentionally resolved at commit are reported separately. The validity key need not incorporate devices or assets that have no effect on the staged artifact. Normal cold and warm loads MUST result in equivalent resolved state.

**Open decisions** [D5 linked DSP precedence](../../architecture/decisions.md#d5-snapshot-and-linked-processing)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| A is using Stage room FX and linked strip processing with a local override. | Save, switch Stage Setup, remove the preset, and reopen A. | The underlying song master chains and link survive. The documented fallback applies and the missing path is diagnosable. |

## Related specs

[S1 Song transition](s1-song-transition.md) · [S3 Song save and schema](s3-song-save-and-schema.md) · [S4 Snapshot recall](s4-snapshot-recall.md) · [P2 Navigation and readiness](p2-navigation-and-readiness.md)
