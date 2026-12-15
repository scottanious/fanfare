#pragma once

#include "MidiLearnBus.h"
#include "StageSetupManager.h"

namespace Fanfare {

inline juce::PopupMenu stageControlSourceMenu(const StageSetupProfile& setup, int firstId) {
    juce::PopupMenu menu;
    int index = 0;
    for (const auto& role : setup.bindings) {
        menu.addItem(firstId + index++, role.aliasName + " / " + role.physicalDeviceName,
                     role.physicalDeviceName.isNotEmpty());
    }
    return menu;
}

inline void learnStageControl(juce::Component& owner, const StageSetupProfile& setup,
                              int roleIndex, StageControl action, int strip,
                              const juce::String& label,
                              std::function<void(bool)> completed = {}, bool follow = false,
                              bool song = false, std::function<bool()> stillCurrent = {}) {
    if (!juce::isPositiveAndBelow(roleIndex, (int)setup.bindings.size()))
        return;
    const auto& role = setup.bindings[(size_t)roleIndex];
    if (role.physicalDeviceName.isEmpty())
        return;

    MidiLearnBus::Target target;
    target.label = "Stage Setup / " + label;
    target.deviceFilter = role.physicalDeviceName;
    if (!stageAction(action).continuous)
        target.minimumValue = 64;

    juce::Component::SafePointer<juce::Component> safe(&owner);
    const auto bind = [safe, id = setup.id, role, action, strip, completed, follow, song,
                       stillCurrent = std::move(stillCurrent)](int number, int channel, StageGesture gesture) {
        if (safe == nullptr || (stillCurrent && !stillCurrent()))
            return;
        auto& manager = StageSetupManager::getInstance();
        const auto devices = manager.resolveDeviceName(StageSetupManager::toAliasToken(role.aliasName));
        const StageControlBinding mapping{action, strip, role.aliasName, number, channel, follow, gesture};
        const bool saved = devices.contains(role.physicalDeviceName)
            && (song ? manager.setSongControl(id, mapping) : manager.setControl(id, mapping));
        if (completed)
            completed(saved);
        if (!saved) {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::WarningIcon, "Stage Setup MIDI Learn",
                "That MIDI input is already assigned in this scope, or the source changed. "
                "The existing assignment was kept.");
        }
    };
    if (!stageAction(action).continuous && !follow)
        target.onStageNote = [bind](int note, int channel) { bind(note, channel, StageGesture::note); };
    MidiLearnBus::getInstance().arm(std::move(target), &owner,
        [bind](int cc, int channel) { bind(cc, channel, StageGesture::cc); });
}

} // namespace Fanfare
