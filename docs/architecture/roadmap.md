# Architecture improvement roadmap

[Software manual](../README.md) · [How upstream trunk works](current-state.md) · [Platform assessment](platform-assessment.md) · [Migration plan](migration-plan.md) · [Current internal contracts](../specs/current/README.md)

The upstream [project roadmap](https://github.com/openrig-host/fanfare/blob/ba115287d23f9eddc8fbcab437d8e9a3d086f681/ROADMAP.md) sets product priorities. This document proposes engineering work that protects those priorities. Start where a performer can lose the current song, get an unexpected output, or believe something was saved when only part of it was. Verify those behaviors on trunk before choosing which improvement to implement. The results should help future feature work in any area of Fanfare.

## Proposed work in order

| Order | Work | What would demonstrate progress |
| --- | --- | --- |
| 1 | **Rehearse failure and recovery on trunk.** Start with a rejected song apply, quitting with an active preload, audio-interface loss and a controlled test of the final audio outputs. | A short repeatable test or rehearsal distinguishes what the app reports from what it can play, which inputs and outputs are working, and whether the prior show state is recoverable. Record which platforms, hardware and plug-ins were actually tested. [Priority checks](platform-assessment.md#highest-priority-checks-on-trunk) |
| 2 | **Make lifecycle outcomes truthful.** Make the applying engine report what it committed and make the owner of preparation stop work before releasing its resources. Begin with one reproduced case. | A rejected ordinary song load leaves the prior graph and status in agreement. A quit or cancellation has a known outcome. The same approach supports a later check for sound replacement, device recovery or another request with a background stage. [Song transition example](../specs/song/s1-song-transition.md) |
| 2 | **Check the signal at its destinations.** Preserve the mixer and its routing model. Verify the final outputs, recorder tap and playback routes, including the intentionally different paths for a monitor mix, direct out and take audition. | Controlled input signals produce the expected output levels and routing. If adjusting buffering or worker behavior, compare callback timing at the same buffer size and hardware configuration. [Mixer and output map](current-state.md#what-happens-when-equipment-or-an-output-changes) |
| 3 | **Prove one saved or installed operation through failure.** Choose a representative song save, sound replacement, recording or Sound Library install based on the first rehearsals. Give that operation a clear completion result and recovery path. | An old file still works, a successful change reaches both live and saved state where relevant, and a failed change either preserves the prior work or explains precisely what needs recovery. [Verification guide](engineering-practice.md#improve-the-confidence-ladder) |
| 4 | **Use upcoming features to strengthen shared boundaries.** A new control, instrument preset, chart action or remote command can prove one reusable operation. Extract a shared policy or test target after a real workflow exposes the overlap. | A second entry point uses the same implementation and testable result. Existing clients and files keep their supported behavior. The next change needs fewer independent updates. [Boundaries](platform-assessment.md#where-to-draw-boundaries-over-time) |

## What good looks like for a follow-up change

Keep one clear place to tell what is playing and what happened to a request. A keyboard, desktop window and tablet can each present that answer in the way that suits them. Keep the audio engine in charge of rendering and the device and plug-in adapters in charge of their platform-specific constraints. Use an explicit result for saved or installed files so support can distinguish a failed operation from a partly successful one.

Before promoting a candidate, test one ordinary performance path and one relevant failure. Use real old data for changes to file formats. Use a signal and known buffer settings for changes to audio. Use the exact intended app bundle for launch, reopen and quit checks. Keep the last tested build and compatible copies of show files available for rehearsal and recovery. [Verification guide](engineering-practice.md) · [Migration plan](migration-plan.md)

## Worked proposals

The song and control specs show how to express a behavior precisely once the desired experience is agreed. Examples include restoring separate audience and headphone levels, which named sound a fader should follow, what Next does after a request, and how a practice metronome relates to the recording. They can help test the design approach. Priority for a product feature comes from the project's goals and the evidence on trunk. [Song specs](../specs/song/README.md) · [Control specs](../specs/control/README.md) · [Open decisions](decisions.md)
