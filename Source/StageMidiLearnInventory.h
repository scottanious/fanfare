#pragma once

#include "FanfareEngine.h"
#include "SetupMidiTriggers.h"
#include "StageControlsPanel.h"

namespace Fanfare {

inline juce::String describeMidiTrigger(const SetupMidiTrigger& binding) {
    if (binding.number < 0)
        return {};
    return binding.toString()
        + (binding.channel > 0 ? " / ch " + juce::String(binding.channel) : " / any channel")
        + (binding.followCcValue ? " / Follow CC" : "");
}

inline juce::String stageCommandAppMapping(StageControl action, int strip) {
    auto& triggers = SetupMidiTriggers::getInstance();
    if (action == StageControl::click)
        return describeMidiTrigger(triggers.getTrigger(SetupMidiTriggers::kClickToggleKey));
    if (action == StageControl::backingPlayPause)
        return describeMidiTrigger(triggers.getTrigger(
            SetupMidiTriggers::backingTriggerKey(strip, SetupMidiTriggers::BackingAction::playPause)));
    return {};
}

inline std::vector<StageControlsPanel::InventoryEntry> collectMidiLearnInventory(FanfareEngine& engine) {
    using Scope = StageControlsPanel::MappingScope;
    using Entry = StageControlsPanel::InventoryEntry;
    std::vector<Entry> entries;
    const auto add = [&](juce::String name, juce::String target, juce::String description,
                         const char* location, Scope scope, juce::String mapping) {
        entries.push_back({std::move(name), std::move(target), std::move(description),
                           location, scope, std::move(mapping)});
    };
    const auto cc = [](int number) -> juce::String {
        return number >= 0 ? "CC " + juce::String(number) : juce::String{};
    };
    auto& triggers = SetupMidiTriggers::getInstance();
    const int songTriggers = triggers.getLibraryTriggerCount();
    add("Library / Load song", {}, "Opens the song associated with the incoming CC or Program Change.",
        "Library > Songs > right-click the song > Learn MIDI Trigger.", Scope::app,
        songTriggers > 0 ? juce::String(songTriggers) + " saved song bindings" : juce::String{});
    add("PDF / Previous page", {}, "Moves back one page in the open PDF chart.",
        "Gig Notepad > previous-page MIDI Learn.", Scope::app,
        describeMidiTrigger(triggers.getTrigger(SetupMidiTriggers::kPdfPrevPageKey)));
    add("PDF / Next page", {}, "Moves forward one page in the open PDF chart.",
        "Gig Notepad > next-page MIDI Learn.", Scope::app,
        describeMidiTrigger(triggers.getTrigger(SetupMidiTriggers::kPdfNextPageKey)));

    const Entry recallSnapshot{"Snapshot / Recall", {}, "Recalls a snapshot in the current song with Program Change.",
                               "Snapshot rail > right-click the snapshot > MIDI Learn.", Scope::song, {}};
    int currentScene = -1;
    const auto scenes = engine.getSceneNamesSnapshot(currentScene);
    for (size_t i = 0; i < scenes.size(); ++i) {
        const auto index = static_cast<int>(i);
        auto entry = recallSnapshot;
        entry.target = juce::String(index + 1) + " / " + scenes[i];
        entry.mapping = describeMidiTrigger({true, engine.getSceneMidiPC(index), engine.getSceneMidiChannel(index)});
        entries.push_back(std::move(entry));
    }

    const Entry fadeStop{"Backing Track / Fade Stop", {}, "Fades out and rewinds the backing track on the selected strip.",
                         "Backing Track player > right-click Fade Stop.", Scope::app, {}};
    const Entry swap{"Mixer / Swap instruments A/B", {}, "Alternates between the two instruments selected for the strip.",
                     "Strip CC Mapping > A/B Swap > Learn.", Scope::song, {}};
    const Entry parameter{"Plug-in / Adjust parameter", {}, "Changes an instrument or effect parameter exposed to the host.",
                          "Strip CC Mapping > select a plug-in and parameter > Learn, or use Quick Learn.", Scope::song, {}};
    const Entry instrument{"Instrument / Adjust control", {}, "Changes a control in a built-in instrument.",
                           "Right-click the control in the instrument's editor to learn MIDI.", Scope::instrument, {}};
    const Entry tuner{"Pedalboard / Toggle tuner", {}, "Turns the pedalboard's tuner on or off.",
                      "Pedalboard > MIDI > Learn Tuner.", Scope::instrument, {}};
    const Entry previousPreset{"Pedalboard / Previous preset", {}, "Loads the previous pedalboard preset.",
                               "Pedalboard > MIDI > Learn Prev Preset.", Scope::instrument, {}};
    const Entry nextPreset{"Pedalboard / Next preset", {}, "Loads the next pedalboard preset.",
                           "Pedalboard > MIDI > Learn Next Preset.", Scope::instrument, {}};
    const Entry scene{"Pedalboard / Recall scene", {}, "Recalls the chosen scene on a pedalboard.",
                      "Pedalboard > right-click the scene > MIDI Learn.", Scope::instrument, {}};
    const Entry bypass{"Pedalboard / Toggle pedal bypass", {}, "Switches the selected pedal in or out of the signal path.",
                       "Pedalboard > right-click the pedal > MIDI Learn Footswitch.", Scope::instrument, {}};
    const Entry mix{"Pedalboard / Adjust pedal mix", {}, "Adjusts the selected pedal's mix or expression amount.",
                    "Pedalboard > right-click the pedal > MIDI Learn Mix / Exp.", Scope::instrument, {}};
    const auto withTarget = [&](Entry entry, juce::String target, juce::String mapping) {
        entry.target = std::move(target);
        entry.mapping = std::move(mapping);
        entries.push_back(std::move(entry));
    };
    for (int i = 0; i < engine.getActiveSlotLimit(); ++i) {
        auto& slot = *engine.getSlot(i);
        const auto strip = "Strip " + juce::String(i) + " / " + slot.getName();
        if (i > 0) {
            withTarget(fadeStop, strip, describeMidiTrigger(triggers.getTrigger(
                SetupMidiTriggers::backingTriggerKey(i, SetupMidiTriggers::BackingAction::fadeStop))));
            withTarget(swap, strip, cc(slot.getSwapCC()));
        }
        const auto mappings = slot.getCCMappings();
        for (int layer = 0; layer < slot.getVisibleChainSlots(); ++layer) {
            const auto plugin = slot.getPluginName(layer);
            if (plugin.isEmpty())
                continue;
            const auto socket = strip + " / Socket " + juce::String(layer + 1) + " / " + plugin;
            if (slot.isChainSlotPedalboard(layer)) {
                const auto& board = slot.getPedalboard(layer);
                withTarget(tuner, socket, cc(board.getTunerCc()));
                withTarget(previousPreset, socket, cc(board.getPrevPresetCc()));
                withTarget(nextPreset, socket, cc(board.getNextPresetCc()));
                for (int s = 0; s < 4; ++s)
                    withTarget(scene, "Scene " + juce::String::charToString('A' + s) + " / " + socket, cc(board.getSceneCc(s)));
                for (int p = 0; p < PedalboardProcessor::kMaxPedals; ++p) {
                    const auto name = board.getPedalName(p);
                    if (name.isEmpty())
                        continue;
                    const auto target = juce::String(p + 1) + " " + name + " / " + socket;
                    withTarget(bypass, target, cc(board.getPedalBypassCc(p)));
                    withTarget(mix, target, cc(board.getPedalMixCc(p)));
                }
                continue;
            }
            const auto parameters = slot.getParameterNames(layer);
            for (int p = 0; p < parameters.size(); ++p) {
                juce::StringArray controls;
                for (const auto& [number, binding] : mappings)
                    if (binding.chainIndex == layer && binding.parameterIndex == p)
                        controls.add(cc(number) + (binding.toggle ? " (toggle)" : ""));
                withTarget(parameter, parameters[p] + " / " + socket, controls.joinIntoString(", "));
            }
            const auto native = [&](const auto& processor, const juce::StringArray& ids) {
                for (const auto& id : ids)
                    withTarget(instrument, id + " / " + socket, cc(processor.getCCForParam(id)));
            };
            if (slot.isChainSlotSoundFont(layer)) {
                const auto& proc = slot.getSoundFont(layer);
                for (const auto& id : proc.ccMappableParams())
                    withTarget(instrument, SoundFontProcessor::paramDisplayLabel(id) + " / " + socket, cc(proc.getCCForParam(id)));
            } else if (slot.isChainSlotB3(layer)) {
                const auto& proc = slot.getB3Organ(layer);
                native(proc, {"drive", "tone", "click", "leakage", "volume", "swell", "scannerDepth", "roomMix",
                              "micSpread", "leslieChorus", "leslieWarmth", "eqLowDb", "eqMidDb", "eqHighDb",
                              "compAmount", "reverbMix", "delayMix", "leslieMode", "leslieBypass", "percOn"});
                for (int d = 0; d < 9; ++d)
                    withTarget(instrument, "Drawbar " + juce::String(d + 1) + " / " + socket,
                               cc(proc.getCCForParam("drawbar" + juce::String(d))));
            } else if (slot.isChainSlotEp(layer)) {
                const auto& proc = slot.getEpPiano(layer);
                native(proc, proc.ccMappableParams());
            } else if (slot.isChainSlotFm(layer)) {
                native(slot.getFmSynth(layer), {"feedback", "volume", "transpose", "algorithm", "lfoRate", "lfoPmd", "lfoAmd"});
            } else if (slot.isChainSlotSynth(layer)) {
                const auto& proc = slot.getSynth(layer);
                const auto& defs = FanfareSynth::paramDefs();
                for (size_t p = 0; p < defs.size(); ++p)
                    withTarget(instrument, juce::String(defs[p].label) + " / " + socket,
                               cc(proc.getCCForParamIndex(static_cast<int>(p))));
            }
        }
    }
    for (const auto* verb : {&recallSnapshot, &fadeStop, &swap, &parameter, &instrument,
                            &tuner, &previousPreset, &nextPreset, &scene, &bypass, &mix})
        if (std::none_of(entries.begin(), entries.end(), [verb](const auto& entry) { return entry.name == verb->name; }))
            entries.push_back(*verb);
    return entries;
}

} // namespace Fanfare
