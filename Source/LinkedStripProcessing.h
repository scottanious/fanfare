#pragma once

#include "StripStateLive.h"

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
        if (!file.hasFileExtension("orstrip") || !file.existsAsFile())
            return {};
        const auto preset = juce::JSON::parse(file);
        const auto strip = preset.getProperty("strip", {});
        return strip.isObject() ? strip : juce::var{};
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
        identity = juce::Uuid();
        path = saved.getProperty("path", "").toString();
        overrides = saved.getProperty("overrides", {}).clone();
        if (!overrides.isObject())
            overrides = juce::var(new juce::DynamicObject());
        auto effective = writeSettings(fallback);
        const auto preset = readPreset(fileFor(path));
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

private:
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
