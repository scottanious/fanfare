# P2. Where Next takes you

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md) · [Live sound terms](../../architecture/terms.md) · [On trunk · Navigation and preload](../current/song/setlist-and-preload.md)

## In a show or rehearsal

You finish the second song in a set, then open a request from the Library. The first proposal is for Next Up to keep showing song three, the one scheduled after your last setlist entry. Loading the request and choosing a new place in the list are separate actions. If the next file is missing, the app should report the missing song and leave your place in the show. These choices are still open for rehearsal.

## Implementation rules

1. The performance session MUST expose the playing song, playing occurrence if applicable, show cursor, next occurrence and readiness. The currently loaded song and the planned next occurrence are independent facts. The show cursor records the position from which the user advances.
2. In the proposed first contract, successfully recalling an occurrence sets the cursor to it. A successful direct recall leaves the cursor where it was and marks the song as playing outside the setlist. Next advances from that anchor. If the same song appears twice, direct recall does not infer which occurrence. A navigation failure leaves the cursor on its previous anchor and reports the failed occurrence.
3. Next Up and preloading MUST be derived from the same next-occurrence computation. Publish pending, warm, degraded, missing and unavailable states precisely enough to decide whether to continue. A warm preload is an optimization and is subject to [song commit](s1-song-transition.md) and dependency checks. Remove or invalidate stale readiness after edits and after a warm plan is consumed.
4. Session recovery MUST associate the remembered cursor with the correct occurrence or a declared legacy fallback. If selectors are based on an old view, the runtime MUST detect and reject a stale selection or resolve the same occurrence. It must never use a reused position to select a different song silently. If an occurrence was removed, explicitly report the resulting resume anchor and Next behavior.
5. A song or occurrence with a missing file remains present in the show data and relinkable. Direct recall, Previous/Next and Next Up use the same policy for it. In the first contract, selecting a missing occurrence reports it and leaves the current anchor. A later explicit Skip can advance the anchor under its own operation.

**Open decisions** [D2 off-list navigation](../../architecture/decisions.md#d2-what-comes-next-after-a-song-request)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| An ordered set is A, B, A, C. B is the cursor and the second A is next. | Directly load an encore via a shortcut, then press Next on desktop or remote. | Encore plays outside the show cursor. Next loads the second A as that occurrence. The first A never becomes active by filename inference. |
| A remote is displaying the second A while the operator rearranges the setlist. | Select the original occurrence from the stale view. | Select that occurrence by identity or reject the stale request. The app never selects the song that inherited its old row. |
| The target song was preloaded and then changed on disk, or a staged dependency changed. | Press Next. | Reuse only a valid plan. The published state and actual song are from the same revision, with preload status reflecting the decision. |

## Related specs

[P1 Songs in a setlist and songs on shortcuts](p1-setlist-and-shortcut-identity.md) · [S1 Switching songs during a show](s1-song-transition.md) · [S5 Sharing sound settings across songs](s5-shared-processing-and-prepared-dependencies.md) · [P5 What the screen and tablet say is happening](p5-runtime-readout.md)
