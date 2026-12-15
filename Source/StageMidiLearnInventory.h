#pragma once

#include "ControllerProfile.h"
#include "FanfareEngine.h"
#include "RigLibrary.h"
#include "SetupMidiTriggers.h"
#include "StageControlsPanel.h"

namespace Fanfare {

inline std::vector<StageControlsPanel::InventoryEntry> collectMidiLearnInventory(FanfareEngine& engine) {
    using Scope = StageControlsPanel::MappingScope;
    std::vector<StageControlsPanel::InventoryEntry> entries;
    const auto add = [&](juce::String name, Scope scope, juce::String mapping, juce::String location) {
        entries.push_back({std::move(name), scope, std::move(mapping), std::move(location)});
    };
    const auto cc = [](int number) -> juce::String {
        return number >= 0 ? "CC " + juce::String(number) : juce::String{};
    };
    const auto channel = [](int number) -> juce::String {
        return number > 0 ? " / ch " + juce::String(number) : " / any channel";
    };
    const auto note = [](int number) { return juce::MidiMessage::getMidiNoteName(number, true, true, 4); };
    const auto range = [&](int low, int high) { return note(low) + " to " + note(high); };
    auto& triggers = SetupMidiTriggers::getInstance();
    const auto appTrigger = [&](juce::String name, const juce::String& key, juce::String location) {
        const auto binding = triggers.getTrigger(key);
        const auto mapping = binding.number < 0 ? juce::String{} : binding.toString() + channel(binding.channel)
            + (binding.followCcValue ? " / Follow CC" : "");
        add(std::move(name), Scope::app, mapping, std::move(location));
    };

    appTrigger("Click / Start / stop (app-wide)", SetupMidiTriggers::kClickToggleKey,
               "Click settings > Learn MIDI. A scoped Click assignment takes precedence.");
    appTrigger("PDF / Previous page", SetupMidiTriggers::kPdfPrevPageKey, "Gig Notepad > PDF previous-page MIDI Learn.");
    appTrigger("PDF / Next page", SetupMidiTriggers::kPdfNextPageKey, "Gig Notepad > PDF next-page MIDI Learn.");

    const auto songs = RigLibrary::getSongsDirectory();
    auto files = songs.findChildFiles(juce::File::findFiles | juce::File::ignoreHiddenFiles, true, "*.json;*.orsong");
    files.sort();
    for (const auto& file : files)
        appTrigger("Load song / " + file.getRelativePathFrom(songs), file.getFileName(),
                   "Library > Songs > right-click the song > Learn MIDI Trigger.");

    int currentScene = -1;
    const auto scenes = engine.getSceneNamesSnapshot(currentScene);
    for (size_t i = 0; i < scenes.size(); ++i) {
        const auto index = static_cast<int>(i);
        const auto pc = engine.getSceneMidiPC(index);
        add("Snapshot " + juce::String(index + 1) + " / " + scenes[i], Scope::song,
            pc < 0 ? juce::String{} : "PC " + juce::String(pc) + channel(engine.getSceneMidiChannel(index)),
            "Snapshot rail > right-click the snapshot > MIDI Learn. Send Program Change.");
    }

    const auto setup = StageSetupManager::getInstance().getActiveSetup();
    for (const auto& role : setup.bindings)
        add("MIDI device role / " + role.aliasName, Scope::setup, role.physicalDeviceName,
            "Stage Setup > device role > Learn. Play a note or send a CC or Program Change.");
    const auto& profile = ControllerProfile::get();
    const auto profileName = profile.getName();
    auto controlIndex = 0;
    for (const auto& control : profile.getControls())
        add("Controller profile / " + control.name + " (" + juce::String(++controlIndex) + ")", Scope::app,
            cc(control.cc), "Controller Profile > " + profileName + " > Learn. Captures a named hardware control.");
    add("Controller profile / Add a hardware control", Scope::configuration, {},
        "Controller Profile > Add control > Learn. Templates can be saved from the profile editor.");

    for (int i = 0; i < engine.getActiveSlotLimit(); ++i) {
        auto& slot = *engine.getSlot(i);
        const auto strip = " / " + juce::String(i) + " " + slot.getName();
        if (i > 0) {
            using Backing = SetupMidiTriggers::BackingAction;
            appTrigger("Backing Track / Play / pause (app-wide)" + strip,
                       SetupMidiTriggers::backingTriggerKey(i, Backing::playPause),
                       "Backing Track player > right-click Play/Pause. A scoped assignment for this strip takes precedence.");
            appTrigger("Backing Track / Fade Stop" + strip, SetupMidiTriggers::backingTriggerKey(i, Backing::fadeStop),
                       "Backing Track player > right-click Fade Stop. The binding follows the strip number.");
            add("Mixer / Swap instruments A/B" + strip, Scope::song, cc(slot.getSwapCC()),
                "Strip CC Mapping > A/B Swap > Learn.");

            for (int pad = 0; pad < 8; ++pad) {
                const auto config = slot.getSampler().getSlotConfig(pad);
                add("Sampler / Pad " + juce::String(pad + 1) + " root and range" + strip, Scope::configuration,
                    range(config.keyLow, config.keyHigh) + " / root " + note(config.rootNote),
                    "Sampler > pad Learn (L). Play a root note, then any other notes to extend the range.");
            }
        }

        const auto hostMappings = slot.getCCMappings();
        for (int layer = 0; layer < slot.getVisibleChainSlots(); ++layer) {
            const auto plugin = slot.getPluginName(layer);
            const auto socket = strip + " / Socket " + juce::String(layer + 1);
            if (i > 0) {
                const auto& settings = slot.getChainSlotSettings(layer);
                add("Keyboard / Layer note range" + socket, Scope::configuration,
                    range(settings.lowNote.load(), settings.highNote.load()),
                    "Strip KEY or Stage Keyboard dock > select the layer > Learn low and high notes.");
            }
            if (plugin.isEmpty())
                continue;

            const auto target = " / " + plugin + socket;
            const auto parameters = slot.isChainSlotPedalboard(layer) ? juce::StringArray{} : slot.getParameterNames(layer);
            for (int p = 0; p < parameters.size(); ++p) {
                juce::StringArray controls;
                for (const auto& [number, binding] : hostMappings)
                    if (binding.chainIndex == layer && binding.parameterIndex == p)
                        controls.add(cc(number) + (binding.toggle ? " (toggle)" : ""));
                add("Plug-in parameter / " + parameters[p] + target, Scope::song, controls.joinIntoString(", "),
                    "Strip CC Mapping > select the plug-in and parameter > Learn, or use Quick Learn.");
            }

            const auto instrumentCc = [&](juce::String name, int number, const char* location) {
                add(std::move(name) + target, Scope::instrument, cc(number), location);
            };
            const auto nativeControls = [&](const auto& processor, const juce::StringArray& ids) {
                for (const auto& id : ids)
                    instrumentCc("Instrument / " + id, processor.getCCForParam(id), "Right-click the control in the instrument editor.");
            };

            if (slot.isChainSlotPedalboard(layer)) {
                const auto& board = slot.getPedalboard(layer);
                instrumentCc("Pedalboard / Tuner", board.getTunerCc(), "Pedalboard > MIDI > Learn Tuner.");
                instrumentCc("Pedalboard / Previous preset", board.getPrevPresetCc(), "Pedalboard > MIDI > Learn Prev Preset.");
                instrumentCc("Pedalboard / Next preset", board.getNextPresetCc(), "Pedalboard > MIDI > Learn Next Preset.");
                for (int scene = 0; scene < 4; ++scene)
                    instrumentCc("Pedalboard / Scene " + juce::String::charToString('A' + scene),
                                 board.getSceneCc(scene), "Pedalboard > right-click the scene > MIDI Learn.");
                for (int pedal = 0; pedal < PedalboardProcessor::kMaxPedals; ++pedal) {
                    const auto name = board.getPedalName(pedal);
                    if (name.isEmpty())
                        continue;
                    const auto title = "Pedalboard / " + juce::String(pedal + 1) + " " + name;
                    instrumentCc(title + " bypass", board.getPedalBypassCc(pedal), "Pedalboard > right-click the pedal > MIDI Learn Footswitch.");
                    instrumentCc(title + " wet mix", board.getPedalMixCc(pedal), "Pedalboard > right-click the pedal > MIDI Learn Mix / Exp.");
                }
            } else if (slot.isChainSlotSoundFont(layer)) {
                const auto& quadra = slot.getSoundFont(layer);
                for (const auto& id : quadra.ccMappableParams())
                    instrumentCc("Instrument / " + SoundFontProcessor::paramDisplayLabel(id), quadra.getCCForParam(id),
                                 "Quadra > right-click the control in the relevant part or FX view.");
                for (int part = 0; part < SoundFontProcessor::kNumParts; ++part) {
                    const auto low = part == 0 ? quadra.partALowNote.load() : quadra.layer(part).lowNote.load();
                    const auto high = part == 0 ? quadra.partAHighNote.load() : quadra.layer(part).highNote.load();
                    add("Quadra / Part " + juce::String::charToString('A' + part) + " key range" + target,
                        Scope::configuration, range(low, high), "Quadra > part settings > Low key or High key Learn.");
                }
            } else if (slot.isChainSlotB3(layer)) {
                const auto& organ = slot.getB3Organ(layer);
                nativeControls(organ, {"drive", "tone", "click", "leakage", "volume", "swell",
                                       "scannerDepth", "roomMix", "micSpread", "leslieChorus", "leslieWarmth",
                                       "eqLowDb", "eqMidDb", "eqHighDb", "compAmount", "reverbMix",
                                       "delayMix", "leslieMode", "leslieBypass", "percOn"});
                for (int drawbar = 0; drawbar < 9; ++drawbar)
                    instrumentCc("Organ / Drawbar " + juce::String(drawbar + 1),
                                 organ.getCCForParam("drawbar" + juce::String(drawbar)),
                                 "Doo-B > right-click a drawbar to learn its instrument CC.");
                add("Organ / Drawbar profile" + target, Scope::configuration, {},
                    "Doo-B > CC profile editor > learn one drawbar or all nine in order.");
                for (const auto& map : organ.getCustomCcMaps()) {
                    juce::StringArray drawbars;
                    for (int number : map.ccs)
                        drawbars.add(number < 0 ? "Unassigned" : cc(number));
                    add("Organ / Drawbar profile / " + map.name + target, Scope::app, drawbars.joinIntoString(", "),
                        "Doo-B > CC profile editor. The nine entries follow drawbar order.");
                }
            } else if (slot.isChainSlotEp(layer)) {
                const auto& piano = slot.getEpPiano(layer);
                nativeControls(piano, piano.ccMappableParams());
            } else if (slot.isChainSlotFm(layer)) {
                const auto& fm = slot.getFmSynth(layer);
                nativeControls(fm, {"feedback", "volume", "transpose", "algorithm", "lfoRate", "lfoPmd", "lfoAmd"});
            } else if (slot.isChainSlotSynth(layer)) {
                const auto& synth = slot.getSynth(layer);
                const auto& defs = FanfareSynth::paramDefs();
                for (size_t p = 0; p < defs.size(); ++p)
                    instrumentCc("Instrument / " + juce::String(defs[p].label), synth.getCCForParamIndex(static_cast<int>(p)),
                                 "Hairspray > right-click the control > MIDI Learn CC.");
            } else if (slot.getPluginInstance(layer) != nullptr) {
                add("Plug-in's own MIDI Learn" + target, Scope::configuration, {},
                    "Open the plug-in editor. Its CC bar offers Pass All CC for MIDI Learn inside the plug-in.");
            }
        }
    }
    return entries;
}

} // namespace Fanfare
