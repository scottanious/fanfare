# P4. Click, cue, count-in and timing

**Status** Draft · [Song spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

- Keep **authored song tempo**, **effective engine tempo**, **track tempo metadata** and **beat phase** distinct. The effective tempo may come from external MIDI clock. Saving the song preserves its authored tempo. A track's BPM estimate alone cannot align click with a rendered track.
- Song click MUST support explicit start, stop and toggle through the declared clock source. Loading a song arms its authored settings and leaves playback stopped. Entering practice does not change a rig's physical routing or live clock source on its own.
- Backing count-in MUST declare which clock and meter it uses. Legacy songs with a track-local count-in preserve the existing track-tempo or 120 BPM and four-beat behavior through compatibility. A new synchronized mode, if selected, MUST specify beat origin, meter, downbeat, resume and seek resynchronization, variable tempo handling and behavior when external clock conflicts. A PDF page has no implied time. Page or section cues require an explicit authoring reference.
- Backing split cue and count-in MUST stay on the appropriate monitoring route. Software click can be sent to FOH only according to the effective Stage Setup output policy. If a two-output setup cannot provide an independent IEM feed, signal that state and use only the declared fallback. FOH playback of the backing track and FOH routing of its cue are separate decisions.

**Open decisions** [D3 practice timing](../../architecture/decisions.md#d3-practice-timing)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| The song has a BPM and meter that differ from the backing track's legacy count-in while external MIDI clock is present. | Start song click, play backing, seek, then recall a new song. | The chosen timing mode and output routing are observable. Authored tempo is preserved on Save. The legacy count-in retains its behavior. The new song starts stopped and stale operations never reach it. |
| The rig has only FOH outputs. | Start software click and load a backing file with a split cue. | The selected routing policy determines whether software click reaches FOH. The backing cue stays off FOH. |

## Related specs

[P3 Chart and backing targets](p3-chart-and-backing-targets.md) · [P5 Runtime readout](p5-runtime-readout.md) · [S2 Live state and New Song](s2-live-state-and-new-song.md) · [C5 Mixer semantics](../control/c5-mixer-semantics.md)
