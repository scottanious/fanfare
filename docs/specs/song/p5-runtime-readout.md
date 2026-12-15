# P5. Runtime readout

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

Desktop, remote and MIDI diagnostics MUST use the same committed song instance and relevant transport targets to report status. At minimum expose media loaded, playing, paused, counting in, fading or unavailable, with a reason where a command cannot run. Also expose current chart page, effective click source and whether click is audible on FOH or IEM for the active output configuration. Distinguish a requested play operation from actual playback after preparation or count-in. Use existing playback and chart components as adapters and keep transport state with the session and engine.

Chart mirroring MUST use the selected song attachment and its resolved page and revision. A song change or reattachment invalidates the old view. A remote unavailable state distinguishes a missing chart from an unavailable remote renderer.

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| A play request begins a count-in and the chart is visible on desktop and remote. | Observe both views until the backing part starts, then change songs. | They report the same committed target and distinguish count-in from playing. The previous chart and play state are invalidated together. |

## Related specs

[P2 Navigation and readiness](p2-navigation-and-readiness.md) · [P3 Chart and backing targets](p3-chart-and-backing-targets.md) · [P4 Click, cue, count-in and timing](p4-click-cue-count-in-and-timing.md) · [S1 Song transition](s1-song-transition.md)
