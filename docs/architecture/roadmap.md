# Fanfare architecture roadmap

Fanfare can keep its live mixer and make recalls predictable by giving hardware routing, song content, control bindings and performance state clear owners. Start at the seams where the same operation already has two meanings. Fix IEM base level versus trim across save, recall and desktop/MIDI/remote, and make a song transition publish success only after it commits. These changes establish the contracts that later work on Controls, setlists and practice can reuse.

[Software manual](../README.md) · [Current-state review](current-state.md) · [Song specs](../specs/song/README.md) · [Control specs](../specs/control/README.md) · [Open decisions](decisions.md)

The [platform assessment](platform-assessment.md) explains the engine, lifecycle and integration boundaries behind this sequence. The [development and verification guide](engineering-practice.md) defines evidence for reviewing each slice.

The [migration plan](migration-plan.md) covers how to assign the work, prepare and verify combined builds, and keep a compatible recovery path during rollout.

## Proposed ownership

| Owner | Owns | Example |
| --- | --- | --- |
| Device layout | A make/model/mode's named controls, signal decoding, drawbar hints and available feedback capabilities. | KeyLab Analog Lab mode and nanoKONTROL2 factory CC mode can coexist. |
| Stage Setup | Endpoints assigned to roles, input conditioning, missing-role policy, audio interface and physical patch, room FX and reusable device bindings. | `@Upper Keys` resolves to the KeyLab on a two-board gig and to the CK88 or no input by explicit choice on a one-board rig. |
| Song | Playable arrangement, intended mix, logical routing, snapshots, chart and backing attachments, authored tempo and song-specific binding exceptions. | Rhodes and organ layers, a chorus snapshot, a chart and a bound backing take. |
| Shared processing preset | Reusable processing and its referenced assets. The song owns the link, any local overrides and compatibility fallback. | A common vocal chain with this song's compressor threshold. |
| Setlist and shortcuts | Authored show order, individual song occurrences and separately addressed direct recalls. | Two occurrences of the same song, with a shortcut for an encore. |
| Running session | Loaded song instance, current occurrence and Next Up, active snapshot, playheads, held notes, live mixer adjustments and practice selection. | Audition a song from the Library and resume the show from the same place. |
| App preferences | Machine and operator choices that apply across rigs and songs, plus separately stored session recovery data. | Reopen last song, UI settings and a deliberately app-wide shortcut. |

The engine can continue to use array indices and atomics. Resolve ownership, references and precedence on preparation or change, then pass the engine concrete targets and values. Existing desktop and remote entry points and the MIDI dispatcher can adopt the same operations incrementally. Each caller keeps its thread and latency constraints. Diagnostics should read the same resolved settings that the relevant dispatcher is using.

```mermaid
flowchart LR
    Rig[Stage Setup and device layouts] --> Resolve[Resolve song and controls]
    Song[Song, snapshots and attachments] --> Resolve
    Preset[Shared processing presets] --> Resolve
    Show[Setlist and shortcuts] --> Session[Performance session]
    Resolve --> Session
    Input[Desktop, MIDI and remote] --> Session
    Session --> Engine[Live mixer and player runtime]
    Session --> Views[Controls, Next Up and Gig Notepad]
```

This keeps two useful addressing modes. A surface can intentionally target the same mixer position on every song. An authored exception can identify a particular song strip or layer. Converting an old positional binding into a song-object reference without knowing the musician's intent would break one of those uses. Start with distinct types inside the app and add durable IDs only where references must survive renaming, moving or rearranging.

## Order of work

| Priority | Slice | Migration seam and exit condition |
| --- | --- | --- |
| 0 | Trustworthy song commit | Propagate the engine's apply outcome through `RigTransitioner` and the normal desktop callback. Keep `Committed`, `Committed with missing dependencies`, `Cancelled` and `Failed` distinguishable. Update current file, next-song cursor, controls and On Load MIDI only after commit. Exercise a rejected engine apply in addition to a parse failure. Define Clean Slate's early teardown outcome explicitly. [S1](../specs/song/s1-song-transition.md) · [S2](../specs/song/s2-live-state-and-new-song.md) |
| 0 | Own in-flight preload through shutdown | Reproduce quitting with a preload blocked at a known point. Make the owning session stop and drain the worker before it releases the engine, and verify late work cannot reach the rack. [Platform lifetime finding](platform-assessment.md#what-limits-development-capacity) |
| 0 | Save and recall the two mixes | Add test and fixture coverage for independent FOH base, IEM base and IEM trim through full Song Save and Load, snapshot and strip import/export. Reuse the existing setters where their semantics match. Keep the legacy remote IEM wire behavior as a trim operation until compatible clients migrate. Then provide an unambiguous IEM base-level operation end to end. [S3](../specs/song/s3-song-save-and-schema.md) · [S4](../specs/song/s4-snapshot-recall.md) · [C5](../specs/control/c5-mixer-semantics.md) |
| 1 | Resolve one rig control workflow | Use the KeyLab/nanoKONTROL case to add a source-qualified resolver for FOH, IEM, mute and click. Reuse the Stage action keys where they express the required semantics. Adapt legacy song mixer CCs and app click at the boundary. Produce an effective binding and reason that local Learn surfaces can show. Prove role fallback, unmatched targets, release ownership and cross-scope collision behavior before broadening the command inventory. [C1](../specs/control/c1-device-roles-and-layouts.md) · [C2](../specs/control/c2-actions-bindings-and-targets.md) · [C3](../specs/control/c3-resolve-before-dispatch.md) · [C4](../specs/control/c4-execution-boundary-and-compatibility.md) |
| 1 | Put show navigation behind one operation | Keep ordered occurrences, cursor, playing file and preload status in the existing setlist/session area. Pass occurrence identity into async operations from the top row, sidebar and remote. Keep legacy `.orset` reading and explicit shortcut recall. Give off-list recall and startup resume one documented behavior. [P1](../specs/song/p1-setlist-and-shortcut-identity.md) · [P2](../specs/song/p2-navigation-and-readiness.md) |
| 2 | Make shared processing and file references predictable | Route song parsing, prepared dependency lookup and capture through shared per-domain codecs a field group at a time. Preserve raw unknown fields through the normal Save path. Add dependency diagnostics and explicit relinking before any ID or package conversion. Use source revisions or fingerprints when a prepared plan depends on shared presets or room FX. [S3](../specs/song/s3-song-save-and-schema.md) · [S5](../specs/song/s5-shared-processing-and-prepared-dependencies.md) |
| 2 | One song backing transport across surfaces | Point the strip UI, Notepad, MIDI and remote at an explicit backing target. Keep break music as a separate runtime context with the same underlying player where useful. Share play/pause, fade and seek operations before deciding how a synchronized practice mode should work. Define routing and tempo behavior with the 6/8 chart scenario. [P3](../specs/song/p3-chart-and-backing-targets.md) · [P4](../specs/song/p4-click-cue-count-in-and-timing.md) · [P5](../specs/song/p5-runtime-readout.md) |
| 3 | Expand command coverage from the runtime model | Add song and snapshot recall, page turns, practice seek, strip/layer parameters and native instrument commands when each has one action meaning and an explicit target. Keep opaque plug-in Learn as an adapter boundary. A broader Controls view can query the resolved model at that point. [C2](../specs/control/c2-actions-bindings-and-targets.md) · [C3](../specs/control/c3-resolve-before-dispatch.md) · [C4](../specs/control/c4-execution-boundary-and-compatibility.md) |

The Stage Setup branch contains typed action keys, device-aware learning and explicit song disables. Bring those pieces forward by behavior with compatibility checks against `develop`'s routing and setlists and the chart practice now on upstream. Use the existing inventory as a catalogue of entry points and acceptance cases. Let the resolved commands and their runtime behavior define what the view reports. [Review of the proposal](current-state.md#what-the-stage-setup-proposal-actually-changes)

## How each slice earns confidence

1. **Characterize legacy files.** Use small synthetic and representative copies for a legacy all-inputs strip, conflicting fader maps, independent IEM level, a song with a saved snapshot, duplicate setlist occurrences, a missing PDF and a moved track. Keep the inputs and expected outcomes versioned when implementation begins. Exercise the live save path as well as the typed codec. [Reviewed selftest coverage](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/tools/selftest.cpp#L249)
2. **Exercise normal entry points.** Run the same operation from the desktop, MIDI and remote wherever it exists. Then change context during the pending operation. Check that the same destination receives the operation or that the stale request is explicitly rejected. Use the saved project, active cursor, engine result and effective binding for assertions.
3. **Verify live invariants.** Use the existing selftest and offline render tools to cover deterministic state and signal behavior. On hardware, measure transition silence and underruns against a baseline at the same sample rate, buffer size and representative rack. Check held notes, release and sustain across snapshot, role loss and song recall. Launch-test the exact local build through the main window and last-song reopen when a build is eventually requested. [Reviewed test targets](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/CMakeLists.txt#L432) · [Quiet-window telemetry](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/Source/FanfareEngine.h#L1244)
4. **Keep compatibility explicit.** Read old data before writing a new schema. Preserve field values and source definitions during migration. Use dual-read or old-client adapters where necessary, and surface conflicts before a save permanently changes what an existing gesture does. Cold and warm recall should produce the same resolved song and outcome.

## Evidence to collect

Record actual KeyLab and nanoKONTROL port names and modes, the behavior of old saved mixes after reload, room FX across an unplugged interface, and Clean Slate on a representative live rack. Use those checks to inform the relevant acceptance examples and the open choices. [Decision register](decisions.md)
