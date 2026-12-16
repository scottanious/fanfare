# Fanfare software manual

Use this manual to agree on what should happen when someone plays a show, then give developers enough detail to build and test it. Each draft spec starts with a rehearsal or show example. Read that first and ask whether the result is what you would expect onstage.

| Start here | What it covers |
| --- | --- |
| [How upstream trunk works](architecture/current-state.md) | The current application across live audio, instruments, files, remote, devices and releases. |
| [Current internal contracts](specs/current/README.md) | Individual source-backed references for developers and agents. Find the existing owner, callers, saved and live state, and what to verify before changing a behavior. |
| [Platform architecture assessment](architecture/platform-assessment.md) | What already works well, the risks worth checking first, and ways to make Fanfare easier to change. |
| [Architecture roadmap](architecture/roadmap.md) | Proposed engineering checks and improvements based on the trunk assessment. |
| [Worked decisions](architecture/decisions.md) | Situations to try together if a draft song or control proposal is taken up. |
| [Live sound and Fanfare terms](architecture/terms.md) | What you hear or operate when the manual talks about a monitor mix, snapshot, click, or other live sound term. |
| [Song specs](specs/song/README.md) | What happens when you open, save, or switch songs, work through a set, or practice with a chart and track. |
| [Control specs](specs/control/README.md) | What should happen when you change keyboards, assign a knob, or adjust a mix. |
| [Agent-assisted migration plan](architecture/migration-plan.md) | Implementation slices, agent handoffs, compatibility and rehearsals that keep the current workflows usable. |
| [Development and verification](architecture/engineering-practice.md) | Review evidence, test coverage, generated assets and release checks for ongoing changes. |

## Review a proposed change together

1. Pick the rehearsal or show example. Say what the performer does, what they should hear or see, and what should happen if something goes wrong.
2. Check whether the example matches the intended way to use Fanfare. If two workflows are reasonable, record the choice and the reason in the [decision register](architecture/decisions.md). **Draft** marks a proposal. The [architecture review](architecture/current-state.md) describes behavior observed in the code.
3. Bring the agreed result into the numbered spec and its acceptance example. Developers and agents use the implementation rules to check details such as which setting is saved or what happens when two devices send the same message.

The assessment is evidence about upstream trunk. The draft specs and worked decisions are examples of how to describe a proposed change. The project's own roadmap and review determine what work to take up.

## Maintain the manual

- Each numbered spec owns one contract in its own file. Refer to that file by ID and link when another spec, a change description or a test depends on it. Keep the ID stable if the title changes.
- Each current contract has its own file. Link to the owning contract when a workflow crosses components. Update it when evidence from a source change or a reproduction changes what people can rely on. [Current contract maintenance](specs/current/README.md#use-and-maintain-these-contracts)
- Each spec records its status and acceptance examples. **MUST** describes a rule for implementation. In a draft it remains a proposed rule. Once a decision is agreed, update the owning spec and record the reasoning and effect on existing songs, settings, or controls.
- Keep the roadmap focused on sequencing and migration. Link it to the specs for behavior. Keep new source investigation in the architecture review and pin source references to the revision actually inspected.
- When a requirement changes, update affected acceptance examples and follow the spec's related links. Check current entry points, legacy data and any applicable real-time constraints. Link to any remaining decision instead of duplicating the rule.
