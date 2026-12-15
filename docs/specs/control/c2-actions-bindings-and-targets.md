# C2. Actions, bindings and targets

**Status** Draft · [Control spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

An action has a stable identifier, value or trigger semantics, eligible target kinds, availability rules and an execution entry point. Bindings can refer to a rig mixer position, song object, setlist occurrence, device role, or an explicit contextual target such as the selected practice player. Names and numeric positions may be displayed together. An action identifier stays stable when its display name changes.

Use the first slice to define `Set FOH level`, `Set IEM base level`, `Set IEM trim`, `Set mute`, `Toggle mute` and `Set` or `Toggle click`. Keep MIDI value conversion at the input boundary. Keep mute state and clock-related execution in their existing engine or session owner. The same operation and target from the desktop, MIDI and remote MUST produce the same state change. A useful compatibility alias preserves the old remote IEM wire semantics with a documented trim mapping. [Current remote fader handler](https://github.com/scottanious/fanfare/blob/9de7be8c37553ea61dbadfa4f119d3580d2d07ef/Source/Web/OpenRigWebServer.cpp#L1326)

The first shared bindings may use fixed mixer positions, including an explicitly supported Monitor In target. A song exception that needs to follow an authored strip or layer uses song identity. A future selected-strip or named mixer-role mapping requires its own declared semantics. Changing the song, renaming a strip, moving position or replacing a layer MUST have a defined effect for each kind of target. A disappeared song object leaves a diagnosable unresolved binding.

**Open decisions** [D1 shared fader targets](../../architecture/decisions.md#d1-mixer-addressing-and-live-adjustments)

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| One mapping targets mixer position 3 and a second mapping targets the organ strip as a song object. | Move the organ to mixer position 5. | The first mapping still resolves to position 3. The second resolves to the organ at position 5. |

## Related specs

[C3 Resolve before dispatch](c3-resolve-before-dispatch.md) · [C4 Execution boundary and compatibility](c4-execution-boundary-and-compatibility.md) · [C5 Mixer semantics](c5-mixer-semantics.md) · [S4 Snapshot recall](../song/s4-snapshot-recall.md) · [P1 Setlist and shortcut identity](../song/p1-setlist-and-shortcut-identity.md)
