# Open architecture decisions

[Software manual](../README.md) · [Roadmap](roadmap.md) · [Current-state review](current-state.md)

Each item is open. Confirm the behavior in the owning spec and record the compatibility implications when a decision is made.

## D1. Mixer addressing and live adjustments

Should a shared fader address a fixed rack position or follow a named part such as Keys or Vocals across songs? Should a venue-level mix adjustment survive a snapshot recall?

Start by testing fixed shared positions with song-local exceptions. Compare the transition from a two-board song with separate instruments to a one-board song with a layered strip. Check whether a live FOH or IEM adjustment should be a session value, an authored mix change or a named snapshot edit. [C2](../specs/control/c2-actions-bindings-and-targets.md) · [C5](../specs/control/c5-mixer-semantics.md) · [S4](../specs/song/s4-snapshot-recall.md)

## D2. Show navigation and shortcuts

After an off-list recall, should Next advance from the existing show cursor, adopt an explicitly selected occurrence, or play a deliberate one-off insertion? Confirm when the numbered shortcut bank is useful and which behavior is expected after a missing or removed occurrence.

Start by testing the anchored Next behavior from `develop` with a repeat song and an off-list encore. Treat a one-off insertion as a distinct operation if needed. [P1](../specs/song/p1-setlist-and-shortcut-identity.md) · [P2](../specs/song/p2-navigation-and-readiness.md)

## D3. Practice timing

Should practice click run independently, share a backing track's tempo, or follow its beat phase through seeks, A–B loops, speed changes and page cues? If synchronization is useful, decide who owns the preference and which track metadata or authoring supports it.

Start by testing explicit Play and Click actions on a chart whose meter and tempo differ from the backing count-in. Add sync only with a clear clock source and timing policy. [P4](../specs/song/p4-click-cue-count-in-and-timing.md)

## D4. Song and snapshot capture

Should Save Song also capture the live mix into the selected snapshot, or should snapshot capture require its own operation? Decide how a saved starting mix and the snapshot highlight should relate when reopening a song.

Exercise legacy Save and Recall behavior first. Preserve its capture policy during the initial IEM round-trip fix, then decide what future saves should capture. [S3](../specs/song/s3-song-save-and-schema.md) · [S4](../specs/song/s4-snapshot-recall.md)

## D5. Snapshot and linked processing

Can a named snapshot explicitly override a DSP field inherited from a shared strip preset? If it can, decide how those overrides persist and how a later preset update rebases them.

Keep the existing skip of linked DSP on snapshot recall during initial migration. Try a shared vocal preset and a song with two snapshots that were captured before the preset was linked. [S4](../specs/song/s4-snapshot-recall.md) · [S5](../specs/song/s5-shared-processing-and-prepared-dependencies.md)

## D6. Backing and break transport boundaries

Should Start seek to file zero or the authored cue-in? What should Fade Stop leave as the next start position? Should break music continue, fade or stop on a full song recall?

Trace the shipped operations from the player, Notepad, MIDI and remote before selecting defaults. Preserve their existing behaviors through compatibility where a changed default would affect a performance. [P3](../specs/song/p3-chart-and-backing-targets.md)
