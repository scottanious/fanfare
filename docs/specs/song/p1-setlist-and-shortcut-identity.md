# P1. Setlist and shortcut identity

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

- A **setlist** has an ordered collection of song occurrences. Each **occurrence** has its own identity within that setlist. Two occurrences can reference the same song and remain distinct when reordered. Explicit operations that address an occurrence MUST carry its identity through async work. Persist occurrence IDs when required for durable references. Legacy lists of paths restore using deterministic file/order compatibility until IDs are available.
- A **song reference** identifies a document. Its path locates the document, and a stable ID can support moves when the application has established identity. Both absolute and legacy relative paths remain readable. A duplicate basename is an ambiguity to resolve explicitly. A copied song or Save As needs a defined identity policy so the app can distinguish a new chart arrangement from relocation of the original.
- A **shortcut** recalls its assigned song directly. Numbered MIDI pads may address a shortcut position. The legacy `.orset` format remains readable as a shortcut map and can be imported into an ordered setlist when the user chooses that operation. The `.orsetlist` show file stores show order. Session recovery carries the current setlist context and cursor separately.
- Desktop top slots, sidebar and remote MUST use the same operation for selecting an occurrence. Numbered shortcuts and direct Library loads use the direct recall operation. If a one-off queue is eventually added, its effects on next, skip, preload and resume must be distinct and observable. Until that decision, a remote command to append to the setlist retains its behavior with an accurate meaning.

**Open decisions** [D2 setlist and shortcuts](../../architecture/decisions.md#d2-show-navigation-and-shortcuts)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| A legacy setlist has two occurrences of the same song file. | Load it, move the second occurrence and save the show. | The two occurrences remain distinct. Moving or reloading one never replaces the other. The show file retains order and the shortcut bank retains its assignments. |

## Related specs

[P2 Navigation and readiness](p2-navigation-and-readiness.md) · [S3 Song save and schema](s3-song-save-and-schema.md) · [C2 Actions, bindings and targets](../control/c2-actions-bindings-and-targets.md)
