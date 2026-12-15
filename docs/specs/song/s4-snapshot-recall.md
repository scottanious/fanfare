# S4. Snapshot recall

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

1. A snapshot MUST target the already loaded song and apply an explicit subset of its values to a compatible live graph. It MUST have an identity within that song independent of its current position if bindings can follow it across a move. The selection highlight MUST distinguish restored song settings from a snapshot actually applied.
2. Preserve fast mixer and playing-state changes, soft bypass, held-note capture, sustain and release rescue. A snapshot may alter documented mix, ranges, layers or routing without instantiating an unrelated graph. Outgoing Snapshot MIDI runs only after the relevant recall, once per successful recall.
3. The snapshot MUST have a declared list of recallable properties. A host-wide binding replacement, active hardware role, external clock preference, or media playhead is outside the proposed subset. Read legacy snapshot MIDI fields through compatibility behavior while a project still relies on them. A future mode that deliberately remaps controls with a snapshot would need explicit ownership and precedence.
4. A snapshot MUST respect the shared-processing contract. A field both linked to a preset and included in snapshot data needs one defined precedence. During initial migration preserve `develop`'s skip of linked DSP on snapshot recall and test it.

**Open decisions** [D1 live mix lifetime](../../architecture/decisions.md#d1-mixer-addressing-and-live-adjustments) · [D4 snapshot capture](../../architecture/decisions.md#d4-song-and-snapshot-capture) · [D5 linked DSP precedence](../../architecture/decisions.md#d5-snapshot-and-linked-processing)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| A song is playing with IEM base 0.35 and a held note. A snapshot saves IEM base 0.50, trim 0.80 and a narrower range. | Recall the snapshot and release the old note. | IEM base and trim match the snapshot. The old note releases and the recall keeps the same song instance. |
| A strip has linked DSP and an older snapshot stores different DSP values for it. | Recall the older snapshot. | During initial migration the resolved linked DSP remains in effect. The snapshot applies its other declared settings. |

## Related specs

[S1 Song transition](s1-song-transition.md) · [S3 Song save and schema](s3-song-save-and-schema.md) · [S5 Shared processing and prepared dependencies](s5-shared-processing-and-prepared-dependencies.md) · [C3 Resolve before dispatch](../control/c3-resolve-before-dispatch.md) · [C5 Mixer semantics](../control/c5-mixer-semantics.md)
