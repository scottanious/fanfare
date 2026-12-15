#pragma once

#include "StageSetupManager.h"

namespace Fanfare {

// A prepared document carries the original song effects alongside the resolved
// live chains. The marker is runtime-only and never written into a song.
inline void prepareRoomEffects(juce::var& song) {
    auto* object = song.getDynamicObject();
    if (object == nullptr || object->hasProperty("_roomEffectsPrepared"))
        return;

    object->setProperty("_roomEffectsPrepared", true);
    const auto room = StageSetupManager::getInstance().getActiveSetup().roomEffects;
    if (!room.isObject())
        return;

    juce::DynamicObject::Ptr original = new juce::DynamicObject();
    for (const auto* bus : {"fohFx", "iemFx"}) {
        original->setProperty(bus, object->getProperty(bus));
        object->setProperty(bus, room.getProperty(bus, {}));
    }
    object->setProperty("_songMasterEffects", juce::var(original.get()));
}

} // namespace Fanfare
