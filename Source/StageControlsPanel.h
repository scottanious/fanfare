#pragma once

#include "ButtonRoles.h"
#include "StageControlLearn.h"
#include "ThemeManager.h"

namespace Fanfare {

class StageControlsPanel final : public juce::Component, private juce::ListBoxModel,
                                 private juce::ChangeListener {
public:
    struct Callbacks {
        std::function<int()> stripLimit;
        std::function<juce::String(int)> stripName;
        std::function<juce::String()> songName;
        std::function<bool(StageControl, int)> available;
        std::function<int(StageControl, int)> legacyMixerCC;
        std::function<void(StageControl, int)> inheritLegacyMixer;
        std::function<void(juce::Component&)> showLegacyMixer;
    };

    explicit StageControlsPanel(Callbacks c) : callbacks(std::move(c)) {
        setOpaque(true);
        addAndMakeVisible(setupContext);
        addAndMakeVisible(songContext);
        for (auto* label : {&setupContext, &songContext})
            label->setFont(juce::FontOptions(15.0f, juce::Font::bold));
        search.onTextChange = [this] { rebuild(); };
        addAndMakeVisible(search);
        addAndMakeVisible(list);
        addAndMakeVisible(status);
        status.setText("Select an action to learn or edit its assignment.", juce::dontSendNotification);
        status.setMinimumHorizontalScale(0.75f);
        scope.addItem("Learn for Stage Setup", 1);
        scope.addItem("Learn for this song", 2);
        scope.setSelectedId(1);
        scope.onChange = [this] { updateButtons(); };
        addAndMakeVisible(scope);
        for (auto* button : {&learn, &useSetup, &clearSetup, &disable, &legacy})
            addAndMakeVisible(*button);
        setButtonRole(learn, ButtonRole::Primary);
        setButtonRole(useSetup, ButtonRole::Standard);
        setButtonRole(clearSetup, ButtonRole::Standard);
        setButtonRole(disable, ButtonRole::Standard);
        setButtonRole(legacy, ButtonRole::Standard);
        learn.onClick = [this] { beginLearn(); };
        useSetup.onClick = [this] { editSongSelection(false); };
        clearSetup.onClick = [this] { clearSharedSelection(); };
        disable.onClick = [this] { editSongSelection(true); };
        list.setRowHeight(42);
        legacy.onClick = [this] { callbacks.showLegacyMixer(legacy); };
        StageSetupManager::getInstance().addChangeListener(this);
        lookAndFeelChanged();
        rebuild();
        setSize(790, 480);
    }

    ~StageControlsPanel() override {
        MidiLearnBus::getInstance().disarmIfOwner(this);
        StageSetupManager::getInstance().removeChangeListener(this);
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(ThemeManager::get(Theme::Role::panel));
    }

    void lookAndFeelChanged() override {
        const auto& theme = ThemeManager::getInstance().active();
        list.setColour(juce::ListBox::backgroundColourId, theme.sunken);
        list.setColour(juce::ListBox::outlineColourId, theme.border);
        list.setOutlineThickness(1);
        search.setColour(juce::TextEditor::backgroundColourId, theme.sunken);
        search.setColour(juce::TextEditor::textColourId, theme.text);
        search.setColour(juce::TextEditor::outlineColourId, theme.border);
        search.setTextToShowWhenEmpty("Search actions, MIDI numbers or device roles", theme.textDim);
        for (auto* label : {&setupContext, &songContext, &status})
            label->setColour(juce::Label::textColourId, theme.text);
        repaint();
    }

    void resized() override {
        auto area = getLocalBounds().reduced(12);
        auto context = area.removeFromTop(30);
        setupContext.setBounds(context.removeFromLeft(context.getWidth() / 2));
        songContext.setBounds(context);
        area.removeFromTop(4);
        search.setBounds(area.removeFromTop(30));
        area.removeFromTop(8);
        auto buttons = area.removeFromBottom(32);
        const int width = buttons.getWidth();
        scope.setBounds(buttons.removeFromLeft(width * 21 / 100).reduced(2));
        learn.setBounds(buttons.removeFromLeft(width * 12 / 100).reduced(2));
        useSetup.setBounds(buttons.removeFromLeft(width * 17 / 100).reduced(2));
        clearSetup.setBounds(buttons.removeFromLeft(width * 16 / 100).reduced(2));
        disable.setBounds(buttons.removeFromLeft(width * 15 / 100).reduced(2));
        legacy.setBounds(buttons.reduced(2));
        status.setBounds(area.removeFromBottom(28));
        list.setBounds(area);
    }

private:
    struct Row {
        StageControl action;
        int strip;
        juce::String name;
        juce::String details;
        juce::String sharedBehindSong;
        bool hasShared = false;
        bool hasOverride = false;
        bool available = true;
    };

    int getNumRows() override { return static_cast<int>(rows.size()); }

    void paintListBoxItem(int number, juce::Graphics& g, int width, int height, bool selected) override {
        if (!juce::isPositiveAndBelow(number, getNumRows()))
            return;
        const auto& row = rows[static_cast<size_t>(number)];
        const auto& theme = ThemeManager::getInstance().active();
        if (selected)
            g.fillAll(theme.sunken.interpolatedWith(theme.accent, 0.24f));
        g.setColour(theme.text);
        g.setFont(14.0f);
        g.drawFittedText(row.name, 8, 0, width / 2 - 8, height, juce::Justification::centredLeft, 1);
        g.setColour(row.available ? theme.text : theme.textDim);
        const int lineHeight = row.sharedBehindSong.isEmpty() ? height : height / 2;
        g.drawFittedText(row.details, width / 2, 0, width / 2 - 8, lineHeight,
                         juce::Justification::centredLeft, 1);
        if (row.sharedBehindSong.isNotEmpty())
            g.drawFittedText(row.sharedBehindSong, width / 2, lineHeight, width / 2 - 8,
                             height - lineHeight, juce::Justification::centredLeft, 1);
    }

    juce::String getNameForRow(int number) override {
        if (!juce::isPositiveAndBelow(number, getNumRows()))
            return {};
        const auto& row = rows[static_cast<size_t>(number)];
        return row.name + ", " + row.details + (row.sharedBehindSong.isEmpty() ? "" : ", " + row.sharedBehindSong);
    }

    void selectedRowsChanged(int) override { updateButtons(); }

    std::optional<Row> selected() const {
        const int index = list.getSelectedRow();
        if (!juce::isPositiveAndBelow(index, static_cast<int>(rows.size())))
            return {};
        return rows[static_cast<size_t>(index)];
    }

    static juce::String describe(const StageSetupProfile& setup, const StageControlBinding& binding) {
        const auto role = std::find_if(setup.bindings.begin(), setup.bindings.end(), [&](const auto& candidate) {
            return candidate.aliasName.equalsIgnoreCase(binding.role);
        });
        const bool unresolved = role == setup.bindings.end() || role->physicalDeviceName.isEmpty();
        return binding.role + (unresolved ? " (unassigned)" : "")
            + (binding.gesture == StageGesture::note ? " / Note " : " / CC ") + juce::String(binding.cc)
            + (binding.channel == 0 ? " / any channel" : " / ch " + juce::String(binding.channel))
            + (binding.follow ? " / Follow CC" : "");
    }

    void rebuild() {
        const auto previous = selected();
        rows.clear();
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        setupContext.setText("Setup  ·  " + setup.name, juce::dontSendNotification);
        const auto name = callbacks.songName ? callbacks.songName() : juce::String{};
        songContext.setText("Song  ·  " + (name.isNotEmpty() ? name : "Untitled song"), juce::dontSendNotification);
        const auto song = manager.getSongControlOverrides();
        const auto query = search.getText().trim();
        int previousRow = -1;
        for (const auto& action : stageActions) {
            const int begin = action.needsStrip ? 1 : -1;
            const int end = action.needsStrip ? callbacks.stripLimit() : 0;
            for (int strip = begin; strip < end; ++strip) {
                const auto matches = [&](const auto& binding) {
                    return binding.action == action.action && binding.strip == strip;
                };
                const auto shared = std::find_if(setup.controls.begin(), setup.controls.end(), matches);
                const auto local = std::find_if(song.begin(), song.end(), matches);
                Row row{action.action, strip,
                    juce::String(action.group) + " / " + action.label, {}, {},
                    shared != setup.controls.end(), local != song.end(), callbacks.available(action.action, strip)};
                if (strip > 0)
                    row.name += " / " + juce::String(strip) + " " + callbacks.stripName(strip);
                const int legacy = callbacks.legacyMixerCC(action.action, strip);
                if (row.hasOverride) {
                    row.details = local->disabled ? "Disabled for this song" : "Song / " + describe(setup, *local);
                } else if (legacy != -1) {
                    row.hasOverride = true;
                    row.details = legacy < 0 ? "Disabled for this song"
                                             : "Song CC " + juce::String(legacy);
                } else if (row.hasShared)
                    row.details = "Setup / " + describe(setup, *shared);
                else
                    row.details = "No Stage Setup assignment";
                if (row.hasOverride && row.hasShared)
                    row.sharedBehindSong = "Overrides setup / " + describe(setup, *shared);
                if (!row.available)
                    row.details += " / unavailable";
                if (query.isNotEmpty()
                    && !(row.name + " " + row.details + " " + row.sharedBehindSong).containsIgnoreCase(query))
                    continue;
                if (previous && previous->action == row.action && previous->strip == strip)
                    previousRow = static_cast<int>(rows.size());
                rows.push_back(std::move(row));
            }
        }
        list.updateContent();
        if (previousRow >= 0)
            list.selectRow(previousRow);
        else
            list.deselectAllRows();
        list.repaint();
        updateButtons();
    }

    void updateButtons() {
        const auto row = selected();
        learn.setEnabled(row.has_value());
        useSetup.setButtonText(row && !row->hasShared ? "Clear song mapping" : "Use Stage Setup");
        useSetup.setEnabled(row && row->hasOverride);
        clearSetup.setEnabled(row && row->hasShared);
        disable.setEnabled(row.has_value());
    }

    void beginLearn() {
        if (MidiLearnBus::getInstance().isArmedForOwner(this)) {
            MidiLearnBus::getInstance().disarmIfOwner(this);
            learn.setButtonText("Learn MIDI");
            status.setText("MIDI Learn cancelled.", juce::dontSendNotification);
            return;
        }
        const auto row = selected();
        if (!row)
            return;
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        const auto generation = manager.getSongControlGeneration();
        const bool song = scope.getSelectedId() == 2;
        const int count = static_cast<int>(setup.bindings.size());
        if (std::none_of(setup.bindings.begin(), setup.bindings.end(), [](const auto& role) {
            return role.physicalDeviceName.isNotEmpty();
        })) {
            status.setText("Assign a MIDI device to a role in Stage Setup first.", juce::dontSendNotification);
            return;
        }
        juce::PopupMenu menu;
        if (stageAction(row->action).allowsFollow) {
            menu.addSubMenu("Press to toggle", stageControlSourceMenu(setup, 1));
            menu.addSubMenu("Follow CC", stageControlSourceMenu(setup, 1 + count));
        } else {
            menu = stageControlSourceMenu(setup, 1);
        }
        juce::Component::SafePointer<StageControlsPanel> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&learn),
            [safe, row = *row, setup, generation, song, count](int choice) {
                if (safe == nullptr || choice <= 0)
                    return;
                const auto isCurrent = [generation, song] {
                    return !song || StageSetupManager::getInstance().getSongControlGeneration() == generation;
                };
                if (!isCurrent())
                    return;
                safe->learn.setButtonText("Cancel Learn");
                safe->status.setText("Move a fader or press the button or pad to assign it.",
                                     juce::dontSendNotification);
                learnStageControl(*safe.getComponent(), setup, (choice - 1) % count, row.action, row.strip,
                    row.name, [safe, row, song](bool success) {
                        if (safe == nullptr)
                            return;
                        if (success && song)
                            safe->callbacks.inheritLegacyMixer(row.action, row.strip);
                        safe->learn.setButtonText("Learn MIDI");
                        safe->status.setText(success ? (song ? "Assigned. Save the song to keep this change."
                                                            : "Assignment saved to Stage Setup.")
                                                     : "Assignment could not be changed.",
                                             juce::dontSendNotification);
                        safe->rebuild();
                    }, choice > count, song, isCurrent);
            });
    }

    void editSongSelection(bool disabled) {
        const auto row = selected();
        if (!row)
            return;
        auto& manager = StageSetupManager::getInstance();
        StageControlBinding binding;
        binding.action = row->action;
        binding.strip = row->strip;
        binding.disabled = disabled;
        const bool success = manager.setSongControl(manager.getActiveSetupId(), binding);
        if (success)
            callbacks.inheritLegacyMixer(row->action, row->strip);
        const auto message = disabled ? "Disabled for this song. Save the song to keep this change."
            : row->hasShared ? "Using the Stage Setup mapping. Save the song to keep this change."
                             : "Song mapping cleared. Save the song to keep this change.";
        status.setText(success ? message : "Assignment could not be changed.",
                       juce::dontSendNotification);
        rebuild();
    }

    void clearSharedSelection() {
        const auto row = selected();
        if (!row || !row->hasShared)
            return;
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        const auto previous = manager.getControl(row->action, row->strip);
        juce::Component::SafePointer<StageControlsPanel> safe(this);
        juce::AlertWindow::showAsync(juce::MessageBoxOptions()
            .withTitle("Clear Stage Setup mapping")
            .withMessage("Remove the shared mapping for " + row->name + " from " + setup.name
                         + "? This applies to every song using that setup.")
            .withButton("Clear setup mapping").withButton("Cancel").withAssociatedComponent(this),
            [safe, row = *row, id = setup.id, previous](int result) {
                if (safe == nullptr || result != 1 || !previous)
                    return;
                auto& manager = StageSetupManager::getInstance();
                const auto current = manager.getControl(row.action, row.strip);
                if (manager.getActiveSetupId() != id || !current || current->cc != previous->cc
                    || current->channel != previous->channel || current->role != previous->role
                    || current->gesture != previous->gesture || current->follow != previous->follow)
                    return;
                StageControlBinding binding;
                binding.action = row.action;
                binding.strip = row.strip;
                if (manager.setControl(id, binding))
                    safe->status.setText("Stage Setup mapping cleared.", juce::dontSendNotification);
                safe->rebuild();
            });
    }

    void changeListenerCallback(juce::ChangeBroadcaster*) override {
        if (!MidiLearnBus::getInstance().isArmedForOwner(this))
            learn.setButtonText("Learn MIDI");
        rebuild();
    }

    Callbacks callbacks;
    std::vector<Row> rows;
    juce::TextEditor search;
    juce::ListBox list{"Stage Setup controls", this};
    juce::Label setupContext, songContext, status;
    juce::ComboBox scope;
    juce::TextButton learn{"Learn MIDI"}, useSetup{"Use Stage Setup"}, clearSetup{"Clear setup mapping"},
        disable{"Disable in song"}, legacy{"Fader profiles / import"};
};

} // namespace Fanfare
