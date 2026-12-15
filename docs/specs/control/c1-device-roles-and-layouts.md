# C1. Device roles and layouts

**Status** Draft · [Control spec index](README.md) · [Roadmap](../../architecture/roadmap.md)

A **device** is an observed MIDI endpoint. A **role** is its assigned job in a Stage Setup. A **layout** labels and interprets the controls the device sends in a particular mode. A **binding** connects a gesture from a source to an action and target. One endpoint may cover several roles, and a role may use a different endpoint in another Stage Setup.

- An explicit endpoint assignment MUST prefer available identifiers and use a saved name or other descriptor for discovery and manual recovery. A changed name, absent endpoint or two ambiguous devices MUST be distinguishable. Existing name-based assignments remain eligible where the match is unambiguous. Give the musician a way to identify the port by playing it. Name collisions must never silently combine devices.
- Resolve playable roles against the active Stage Setup with an explicit missing-role policy. For new roles the conservative default is no input until assigned. Migrate old all-inputs behavior with a marker for its legacy origin. Reusing Main Keys for Upper Keys MUST produce a clear effective route. A keyboard replacement should inherit performance-control bindings only where a role, layout and conditioning contract make the gesture equivalent or the user explicitly maps it.
- A Stage Setup MUST support independent layouts for the KeyLab and nanoKONTROL. Existing templates and the global profile supply import defaults. Button behavior, absolute or relative values and drawbar ordering belong to the hardware mode. Replacing or editing a layout should change bindings only via a declared source resolution or migration.
- Audio routing MUST distinguish logical FOH, IEM and direct outputs from an available physical channel. Stage Setup activation reports the effective device, missing or fallback routing and room FX owner. When hardware is absent, follow the configured fallback and surface the effective route. The audio engine continues to own final channel bounds and render rules.

## Acceptance examples

| Given | Action | Expected result |
| --- | --- | --- |
| Piano and organ refer to Main Keys and Upper Keys in a two-board song. | Change to a one-board setup with Upper Keys explicitly using Main Keys, then to one with Upper Keys unassigned. | First both roles resolve to the one keyboard and song splits/layers decide sound. Then Upper Keys is inactive. The control surface and its faders retain their own route. |
| Two enabled endpoints have identical display names and only a legacy saved name is available. | Resolve the Control Surface role. | Report the ambiguity and allow the operator to identify the endpoint by playing it. |

## Related specs

[C3 Resolve before dispatch](c3-resolve-before-dispatch.md) · [C4 Execution boundary and compatibility](c4-execution-boundary-and-compatibility.md) · [C5 Mixer semantics](c5-mixer-semantics.md)
