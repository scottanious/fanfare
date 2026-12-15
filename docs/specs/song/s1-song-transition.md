# S1. Song transition

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

A **song document** is the saved arrangement. A **prepared song** is a particular document revision with resolved references, routing, applicable overrides, dependencies and any staged plug-ins. A **song instance** is one committed activation in the live engine. Two recalls of the same file create distinct instances.

1. All full-song entry points MUST identify a song and the origin of the recall. Origins include an authored setlist occurrence, a direct Library or shortcut recall, startup reopen and New Song. The [setlist spec](p2-navigation-and-readiness.md) defines cursor effects for that origin.
2. Load MUST validate and resolve against a consistent Stage Setup and dependency revision. For a compatible update during preparation, rebuild affected inputs or revalidate before commit. An obsolete prepared plan MUST be discarded safely, including its staging resources. Keep the live graph available during ordinary validation and preparation.
3. The engine MUST return an explicit outcome. A committed outcome records the active song instance and any missing or degraded dependencies. Cancellation and failure report whether the previous song is still playable. A rejected quiet window MUST be recognized as a failed apply. An async callback completing is evidence that the callback finished.
4. Only a committed transition changes the current song identity, published rack and song control context, last-song recovery state and playing entry. Fire Song On Load MIDI once for that commit. Where a setlist entry is the origin, keep the playing file and occurrence update consistent. Publish enough state for the desktop, remote and MIDI routing to agree on which song is active.
5. Clean Slate is an existing early-teardown path for plug-ins requiring isolation. Before teardown the application MUST check that the request is still current. After teardown, a cancelled or failed result MUST describe the actual engine state and available recovery. The product can continue to support a marked Clean Slate path while normal recall preserves the prior graph before commit.

Reference seams are the apply result in `FanfareEngine`, completion in `RigTransitioner`, and publication in `loadRigAsync`. Preserve staged plug-in reuse and engine control of the quiet window. [Apply](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/Source/FanfareEngine.cpp#L1847), [transition](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/Source/RigTransitioner.h#L121), [desktop publication](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/Source/MainComponent_RigOps.cpp#L372)

| Commit result | Session effect | Observable result |
| --- | --- | --- |
| Committed | Promote the new song instance and any setlist occurrence in the same publication step. | Current song and effective bindings refer to the new instance. On Load MIDI runs once. |
| Committed with missing dependencies | Promote the new instance and publish the dependency diagnostics with it. | The musician can identify what loaded and what needs attention. |
| Cancelled or failed before mutation | Keep the previous live instance as the current song. | Previous song, cursor and bindings stay aligned. Show the request outcome and reason. |
| Failed after unavoidable destructive preparation | Invalidate the previous live instance if its graph is unavailable. Keep the last committed document and show cursor as recovery references. | The engine and surfaces show the actual availability and a recovery path. Neither song receives spurious On Load MIDI. |

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| Song A is live at setlist entry A and the engine denies the quiet window for B. | Request B by Next, then by direct recall. | The attempt fails. A's engine, current file, cursor, click and bindings remain associated with A. B sends no On Load MIDI. |
| B refers to an unavailable plug-in and can otherwise load. | Recall B. | Result is committed with a missing dependency. Rack, context, status and cursor consistently refer to B. |

## Related specs

[S2 Live state and New Song](s2-live-state-and-new-song.md) · [S5 Shared processing and prepared dependencies](s5-shared-processing-and-prepared-dependencies.md) · [P2 Navigation and readiness](p2-navigation-and-readiness.md)
