#pragma once

#include "StripStateLive.h"
#include <map>

namespace Fanfare {

class LinkedStripProcessing {
public:
    bool isLinked() const { return path.isNotEmpty(); }
    juce::File getPresetFile() const { return fileFor(path); }
    const juce::Uuid& getIdentity() const { return identity; }

    static juce::var writeSettings(const ChannelStripSettings& settings) {
        juce::DynamicObject::Ptr object = new juce::DynamicObject();
        writeStripToObject(*object, settings);
        return juce::var(object.get());
    }

    static juce::File fileFor(const juce::String& path) {
        if (path.isEmpty())
            return {};
        if (juce::File::isAbsolutePath(path))
            return juce::File(path);
        return FanfareConstants::getAppDirectory().getChildFile("strips").getChildFile(path);
    }

    static juce::var readPreset(const juce::File& file) {
        return readPresetFile(file).getProperty("strip", juce::var{});
    }

    bool link(const juce::File& file, FanfareDSP::ChannelStripProcessor& dsp) {
        if (!readPreset(file).isObject())
            return false;
        auto* object = new juce::DynamicObject();
        const auto library = FanfareConstants::getAppDirectory().getChildFile("strips");
        object->setProperty("path", file.isAChildOf(library) ? file.getRelativePathFrom(library)
                                                            : file.getFullPathName());
        auto settings = restore(juce::var(object), captureStrip(dsp));
        applyStrip(dsp, settings, true, true, true);
        return true;
    }

    ChannelStripSettings restore(const juce::var& saved, const ChannelStripSettings& fallback) {
        return restore(saved, fallback, readPresetFile(fileFor(saved.getProperty("path", "").toString())));
    }

    ChannelStripSettings restore(const juce::var& saved, const ChannelStripSettings& fallback,
                                 const juce::var& presetFile) {
        identity = juce::Uuid();
        path = saved.getProperty("path", "").toString();
        overrides = saved.getProperty("overrides", {}).clone();
        if (!overrides.isObject())
            overrides = juce::var(new juce::DynamicObject());
        auto effective = writeSettings(fallback);
        const auto preset = presetFile.getProperty("strip", juce::var{});
        shared = juce::var();
        if (preset.isObject()) {
            ChannelStripSettings base;
            readStripFromObject(preset, base, true);
            shared = writeSettings(base);
            effective = shared.clone();
            for (const auto& property : overrides.getDynamicObject()->getProperties())
                if (effective.hasProperty(property.name))
                    effective.getDynamicObject()->setProperty(property.name, property.value);
        }
        ChannelStripSettings settings;
        readStripFromObject(effective, settings, true);
        baseline = writeSettings(settings);
        return settings;
    }

    juce::var save(const ChannelStripSettings& current) const {
        if (!isLinked())
            return {};
        auto delta = overrides.clone();
        auto* properties = delta.getDynamicObject();
        const auto live = writeSettings(current);
        if (properties == nullptr || !baseline.isObject())
            return {};

        for (const auto& field : live.getDynamicObject()->getProperties()) {
            if (same(field.value, baseline.getProperty(field.name, {})))
                continue;
            if (shared.hasProperty(field.name) && same(field.value, shared.getProperty(field.name, {})))
                properties->removeProperty(field.name);
            else
                properties->setProperty(field.name, field.value);
        }

        auto* link = new juce::DynamicObject();
        link->setProperty("path", path);
        link->setProperty("overrides", delta);
        return juce::var(link);
    }

    bool reload(FanfareDSP::ChannelStripProcessor& dsp, bool resetOverrides) {
        if (!isLinked() || !readPreset(fileFor(path)).isObject())
            return false;
        auto current = captureStrip(dsp);
        auto link = save(current);
        if (resetOverrides)
            link.getDynamicObject()->removeProperty("overrides");
        auto resolved = restore(link, current);
        applyStrip(dsp, resolved, true, true, true);
        return true;
    }

    static bool isAudioUnitEffect(const juce::String& path) {
        return path.trim().startsWithIgnoreCase("AudioUnit:Effects/");
    }

    static juce::var readPresetFile(const juce::File& file) {
        if (!file.hasFileExtension("orstrip") || !file.existsAsFile())
            return {};
        const auto preset = juce::JSON::parse(file);
        return preset.getProperty("strip", juce::var{}).isObject() ? preset : juce::var{};
    }

    static juce::var entryAt(const juce::var& chain, int index) {
        if (const auto* entries = chain.getArray())
            return (*entries)[index];
        return {};
    }

    static bool isEffect(const juce::var& entry) {
        return isAudioUnitEffect(entry.getProperty("path", "").toString());
    }

    static bool sameEffect(const juce::var& a, const juce::var& b) {
        return a.getProperty("path", "").toString() == b.getProperty("path", "").toString()
            && a.getProperty("state", "").toString() == b.getProperty("state", "").toString();
    }

    struct AudioUnits {
        juce::var chain;
        juce::Array<juce::var> overrides;
    };

    static AudioUnits resolveAudioUnits(const juce::var& link, const juce::var& songChain,
                                        const juce::var& preset, bool relink = false) {
        AudioUnits result{songChain.clone(), {}};
        const auto sharedChain = preset.getProperty("chain", juce::var{});
        const auto stored = link.getProperty("audioUnitOverrides", juce::var{});
        if (const auto* entries = stored.getArray())
            result.overrides = *entries;

        // Legacy links kept AU state in the song. Preserve divergent copies.
        if (!stored.isArray() || relink) {
            for (int i = 0; i < songChain.size(); ++i) {
                const auto own = entryAt(songChain, i);
                const auto shared = entryAt(sharedChain, i);
                if (isEffect(own) && (own.getProperty("path", "") != shared.getProperty("path", "")
                                     || (!relink && !sameEffect(own, shared))))
                    result.overrides.addIfNotAlreadyThere(i);
            }
        }

        if (!preset.isObject())
            return result;

        for (int i = 0; i < juce::jmax(songChain.size(), sharedChain.size()); ++i) {
            const auto own = entryAt(songChain, i);
            const auto shared = entryAt(sharedChain, i);
            if (result.overrides.contains(i) || (own.isObject() && !isEffect(own)))
                continue;
            if (!isEffect(shared) && !isEffect(own))
                continue;

            auto inherited = isEffect(shared) ? shared.clone() : juce::var{};
            if (inherited.isObject() && own.isObject()) {
                // Keep the song's socket controls when inheriting AU state.
                auto* object = inherited.getDynamicObject();
                for (const auto* property : {"lowNote", "highNote", "level", "enabled", "midiChannel", "parallel"}) {
                    object->removeProperty(property);
                    if (own.hasProperty(property))
                        object->setProperty(property, own.getProperty(property, juce::var{}));
                }
            }
            if (i >= result.chain.size())
                result.chain.resize(i + 1);
            result.chain[i] = inherited;
        }
        return result;
    }

    // Both the builder and the live rack use this snapshot of the preset.
    static void prepareSong(juce::var& song) {
        auto channels = song.getProperty("channels", juce::var{});
        if (auto* slots = channels.getArray()) {
            for (auto& slot : *slots) {
                const auto link = slot.getProperty("processingLink", juce::var{});
                if (!link.isObject() || slot.hasProperty("_linkedStripPreset"))
                    continue;
                const auto preset = readPresetFile(fileFor(link.getProperty("path", "").toString()));
                const auto resolved = resolveAudioUnits(link, slot.getProperty("chain", juce::var{}), preset);
                auto* object = slot.getDynamicObject();
                object->setProperty("_linkedStripPreset", preset);
                object->setProperty("chain", resolved.chain);
                object->setProperty("_linkedAudioUnitOverrides", resolved.overrides);
            }
        }
    }

    void setAudioUnitBaseline(const AudioUnits& effective, const juce::var& preset) {
        audioUnitBaseline = effective.chain.clone();
        sharedAudioUnits = preset.getProperty("chain", juce::var{});
        audioUnitOverrides = effective.overrides;
        unavailableAudioUnits.clear();
    }

    void observeAppliedAudioUnit(int index, const juce::var& live) {
        const auto expected = entryAt(audioUnitBaseline, index);
        if (!isEffect(expected))
            return;
        if (isEffect(live) && live.getProperty("path", "") == expected.getProperty("path", ""))
            audioUnitBaseline[index].getDynamicObject()->setProperty("state", live.getProperty("state", ""));
        else
            unavailableAudioUnits.emplace(index, expected);
    }

    bool hasUnavailableAudioUnits() const { return !unavailableAudioUnits.empty(); }

    juce::var retainUnavailableAudioUnits(const juce::var& liveChain) const {
        if (unavailableAudioUnits.empty())
            return liveChain;
        auto chain = liveChain.clone();
        for (const auto& [index, saved] : unavailableAudioUnits) {
            if (entryAt(chain, index).isObject())
                continue;
            if (index >= chain.size())
                chain.resize(index + 1);
            chain[index] = saved;
        }
        return chain;
    }

    juce::var save(const ChannelStripSettings& current, const juce::var& liveChain) const {
        auto link = save(current);
        if (auto* object = link.getDynamicObject()) {
            auto saved = audioUnitOverrides;
            for (int i = 0; i < juce::jmax(liveChain.size(), audioUnitBaseline.size()); ++i) {
                const auto live = entryAt(liveChain, i);
                const auto before = entryAt(audioUnitBaseline, i);
                if ((!isEffect(live) && !isEffect(before)) || sameEffect(live, before))
                    continue;
                // Keep an explicit removal even if the shared preset is temporarily missing.
                if (isEffect(live) && sameEffect(live, entryAt(sharedAudioUnits, i)))
                    saved.removeAllInstancesOf(i);
                else
                    saved.addIfNotAlreadyThere(i);
            }
            object->setProperty("audioUnitOverrides", saved);
        }
        return link;
    }

private:
    juce::var audioUnitBaseline, sharedAudioUnits;
    juce::Array<juce::var> audioUnitOverrides;
    std::map<int, juce::var> unavailableAudioUnits;

    static bool same(const juce::var& left, const juce::var& right) {
        if (left.isArray() || right.isArray())
            return juce::JSON::toString(left, true) == juce::JSON::toString(right, true);
        return left == right;
    }

    juce::Uuid identity;
    juce::String path;
    juce::var shared, baseline, overrides;
};

} // namespace Fanfare
