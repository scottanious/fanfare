#pragma once

#include "ButtonRoles.h"
#include "FanfareEngine.h"

namespace Fanfare {

class GigBackingTransport final : public juce::Component, private juce::Timer {
public:
    explicit GigBackingTransport(FanfareEngine& e) : engine(e) {
        track.setTextWhenNothingSelected("No backing track");
        track.setTooltip("Choose which song strip to control");
        track.onChange = [this] { refresh(); };
        addAndMakeVisible(track);

        setButtonRole(play, ButtonRole::Primary);
        play.setTooltip("Play or pause the selected song backing track");
        play.onClick = [this] {
            if (auto* player = selectedPlayer(); player != nullptr && canPlay(*player))
                player->togglePlayPause();
            refresh();
        };
        addAndMakeVisible(play);

        setButtonRole(fade, ButtonRole::Standard);
        fade.setTooltip("Fade out and stop the selected song backing track");
        fade.onClick = [this] {
            if (auto* player = selectedPlayer(); player != nullptr
                && canPlay(*player) && player->isPlaying())
                player->stopWithFadeOut();
            refresh();
        };
        addAndMakeVisible(fade);

        setButtonRole(open, ButtonRole::Standard);
        open.setTooltip("Open this strip's Backing Track player to choose a file, edit markers, or learn MIDI");
        open.onClick = [this] {
            if (selectedPlayer() != nullptr && onOpenPlayer)
                onOpenPlayer(track.getSelectedId() - 1);
        };
        addAndMakeVisible(open);

        refresh();
        startTimerHz(5);
    }

    ~GigBackingTransport() override { stopTimer(); }

    std::function<void(int)> onOpenPlayer;
    std::function<void()> onAvailabilityChanged;
    bool hasPlayer() const { return !choices.empty(); }

    void resized() override {
        auto row = getLocalBounds();
        open.setBounds(row.removeFromRight(86).reduced(2, 1));
        fade.setBounds(row.removeFromRight(84).reduced(2, 1));
        play.setBounds(row.removeFromRight(70).reduced(2, 1));
        track.setBounds(row.reduced(2, 1));
    }

private:
    struct Choice {
        int id;
        juce::String name;
        bool operator==(const Choice&) const = default;
    };

    static bool canPlay(const Mp3PlayerProcessor& player) {
        return player.hasBackingTrackForMidi() && !player.isBackingTrackFadePending();
    }

    Mp3PlayerProcessor* selectedPlayer() {
        const int index = track.getSelectedId() - 1;
        if (!juce::isPositiveAndBelow(index, engine.getNumSlots()))
            return nullptr;
        auto& player = engine.getSlot(index)->getMp3Player();
        return player.getPlayerMode() == Mp3PlayerProcessor::PlayerMode::BackingTrack
            ? &player : nullptr;
    }

    void refresh() {
        std::vector<Choice> next;
        for (int index = 0; index < engine.getNumSlots(); ++index) {
            auto* slot = engine.getSlot(index);
            auto& player = slot->getMp3Player();
            if (player.getPlayerMode() != Mp3PlayerProcessor::PlayerMode::BackingTrack)
                continue;
            const auto name = juce::File(player.getBoundTrackPath()).getFileNameWithoutExtension();
            next.push_back({index + 1, slot->getName() + " / " + (name.isEmpty() ? "Choose a track" : name)});
        }
        if (next != choices) {
            const bool wasAvailable = hasPlayer();
            const int previous = track.getSelectedId();
            choices = std::move(next);
            track.clear(juce::dontSendNotification);
            for (const auto& choice : choices)
                track.addItem(choice.name, choice.id);
            if (hasPlayer())
                track.setSelectedId(track.indexOfItemId(previous) >= 0 ? previous : choices.front().id,
                                    juce::dontSendNotification);
            if (wasAvailable != hasPlayer() && onAvailabilityChanged)
                onAvailabilityChanged();
        }
        auto* player = selectedPlayer();
        const bool isFading = player != nullptr && player->isBackingTrackFadePending();
        const bool isPlaying = player != nullptr && player->isPlaying();
        play.setButtonText(isFading ? "Fading..." : isPlaying ? "Pause" : "Play");
        play.setEnabled(player != nullptr && canPlay(*player));
        fade.setEnabled(player != nullptr && isPlaying && canPlay(*player));
        open.setEnabled(player != nullptr && (bool)onOpenPlayer);
    }

    void timerCallback() override {
        if (isShowing())
            refresh();
    }

    FanfareEngine& engine;
    juce::ComboBox track;
    juce::TextButton play{"Play"}, fade{"Fade Stop"}, open{"Open Player"};
    std::vector<Choice> choices;
};

} // namespace Fanfare
