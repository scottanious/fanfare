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
                              std::function<void(bool)> completed = {}, bool follow = false) {
    if (!juce::isPositiveAndBelow(roleIndex, (int)setup.bindings.size()))
        return;
    const auto& role = setup.bindings[(size_t)roleIndex];
    if (role.physicalDeviceName.isEmpty())
        return;

    MidiLearnBus::Target target;
    target.label = "Stage Setup / " + label;
    target.deviceFilter = role.physicalDeviceName;
    if (action == StageControl::mute || action == StageControl::click)
        target.minimumValue = 64;

    juce::Component::SafePointer<juce::Component> safe(&owner);
    MidiLearnBus::getInstance().arm(std::move(target), &owner,
        [safe, id = setup.id, role, action, strip, completed, follow](int cc, int channel) {
            if (safe == nullptr)
                return;
            auto& manager = StageSetupManager::getInstance();
            const auto devices = manager.resolveDeviceName(StageSetupManager::toAliasToken(role.aliasName));
            const bool saved = devices.contains(role.physicalDeviceName)
                && manager.setControl(id, {action, strip, role.aliasName, cc, channel, follow});
            if (completed)
                completed(saved);
            if (!saved) {
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                    "Stage Setup MIDI Learn",
                    "That MIDI control is already assigned in this setup, or the source changed.");
            }
        });
}

} // namespace Fanfare
