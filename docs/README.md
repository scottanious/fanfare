# Fanfare software manual

Use this manual to trace how Fanfare works today, see which behavior is proposed, and find the contract and acceptance examples for a change.

| Start here | What it covers |
| --- | --- |
| [Architecture review](architecture/current-state.md) | Observed behavior and source evidence for gig setup, song recall, setlists and practice. |
| [Platform architecture assessment](architecture/platform-assessment.md) | Reusable design, lifecycle boundaries, real-time constraints and the parts of the platform that limit ongoing development. |
| [Architecture roadmap](architecture/roadmap.md) | Proposed ownership boundaries and the order in which to harmonize existing paths. |
| [Agent-assisted migration plan](architecture/migration-plan.md) | Implementation slices, agent handoffs, compatibility and rehearsals that keep the current workflows usable. |
| [Song specs](specs/song/README.md) | Song state, reload, snapshots, setlists, charts, backing tracks and click. |
| [Control specs](specs/control/README.md) | Stage Setup, routing roles, device layouts, bindings, dispatch and the live mixer. |
| [Open architecture decisions](architecture/decisions.md) | Behavior choices needed to finalize the draft contracts. |
| [Development and verification](architecture/engineering-practice.md) | Review evidence, test coverage, generated assets and release checks for ongoing changes. |

## Maintain the manual

- Each numbered spec owns one contract in its own file. Refer to that file by ID and link when another spec, a change description or a test depends on it. Keep the ID stable if the title changes.
- Each spec records its status and acceptance examples. **Draft** and **MUST** together describe a proposed requirement. Once agreed, update the owning spec and record the decision with the reasoning and effect on compatibility.
- Keep the roadmap focused on sequencing and migration. Link it to the specs for behavior. Keep new source investigation in the architecture review and pin source references to the revision actually inspected.
- When a requirement changes, update affected acceptance examples and follow the spec's related links. Check current entry points, legacy data and any applicable real-time constraints. Link to any remaining decision instead of duplicating the rule.
