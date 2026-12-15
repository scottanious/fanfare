#pragma once

#include "ButtonRoles.h"
#include "StageControlLearn.h"
#include "ThemeManager.h"
#include <array>

namespace Fanfare {

class StageControlsPanel final : public juce::Component, private juce::TableListBoxModel,
                                 private juce::ChangeListener {
public:
    enum class MappingScope { app, setup, song, instrument, configuration };

    struct InventoryEntry {
        juce::String name;
        MappingScope scope;
        juce::String mapping;
        juce::String location;
    };

    struct Callbacks {
        std::function<std::vector<InventoryEntry>()> inventory;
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
        search.onTextChange = [this] { applyFilter(); };
        addAndMakeVisible(search);
        for (size_t i = 0; i < filters.size(); ++i) {
            auto& button = filters[i];
            button.setClickingTogglesState(true);
            button.setRadioGroupId(1);
            button.onClick = [this, i] {
                filter = static_cast<Filter>(i);
                applyFilter();
            };
            addAndMakeVisible(button);
        }
        table.setModel(this);
        table.setTitle("MIDI control mappings");
        table.setRowHeight(44);
        table.setHeaderHeight(28);
        auto& header = table.getHeader();
        header.setPopupMenuActive(false);
        header.addColumn("Action", actionColumn, 200, 90, -1, juce::TableHeaderComponent::visible);
        header.addColumn("Stage Setup mapping", setupColumn, 230, 90, -1, juce::TableHeaderComponent::visible);
        header.addColumn("This song", songColumn, 206, 90, -1, juce::TableHeaderComponent::visible);
        header.addColumn("Assignment", assignmentColumn, 165, 90, -1, juce::TableHeaderComponent::visible);
        addAndMakeVisible(table);
        empty.setJustificationType(juce::Justification::centred);
        empty.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(empty);
        for (auto* label : {&selection, &detail, &status}) {
            label->setJustificationType(juce::Justification::centredLeft);
            addAndMakeVisible(*label);
        }
        selection.setFont(juce::FontOptions(15.0f, juce::Font::bold));
        for (auto* button : {&learn, &useSetup, &more, &profiles})
            addAndMakeVisible(*button);
        setButtonRole(learn, ButtonRole::Primary);
        learn.onClick = [this] { beginLearn(); };
        useSetup.onClick = [this] {
            if (const auto* row = selected())
                editSongSelection(*row, false);
        };
        more.onClick = [this] { showMore(); };
        profiles.onClick = [this] { callbacks.showLegacyMixer(profiles); };
        StageSetupManager::getInstance().addChangeListener(this);
        lookAndFeelChanged();
        rebuild();
        setSize(920, 530);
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
        table.setColour(juce::ListBox::backgroundColourId, theme.sunken);
        table.setColour(juce::ListBox::outlineColourId, theme.border);
        table.setOutlineThickness(1);
        auto& header = table.getHeader();
        header.setColour(juce::TableHeaderComponent::backgroundColourId, theme.panel);
        header.setColour(juce::TableHeaderComponent::textColourId, theme.text);
        header.setColour(juce::TableHeaderComponent::outlineColourId, theme.border);
        header.setColour(juce::TableHeaderComponent::highlightColourId, theme.border);
        search.setColour(juce::TextEditor::backgroundColourId, theme.sunken);
        search.setColour(juce::TextEditor::textColourId, theme.text);
        search.setColour(juce::TextEditor::outlineColourId, theme.border);
        search.setTextToShowWhenEmpty("Search actions, inputs or editors", theme.textDim);
        for (auto* label : {&setupContext, &songContext, &selection, &status})
            label->setColour(juce::Label::textColourId, theme.text);
        for (auto* label : {&empty, &detail})
            label->setColour(juce::Label::textColourId, theme.textDim);
        table.updateContent();
        repaint();
    }

    void resized() override {
        auto area = getLocalBounds().reduced(12);
        auto context = area.removeFromTop(30);
        profiles.setBounds(context.removeFromRight(158));
        setupContext.setBounds(context.removeFromLeft(context.getWidth() / 2));
        songContext.setBounds(context);
        area.removeFromTop(8);
        auto toolbar = area.removeFromTop(30);
        for (int i = static_cast<int>(filters.size()) - 1; i >= 0; --i)
            filters[static_cast<size_t>(i)].setBounds(toolbar.removeFromRight(i == 1 ? 132 : 96).reduced(2, 0));
        toolbar.removeFromRight(8);
        search.setBounds(toolbar);
        area.removeFromTop(8);

        auto buttons = area.removeFromBottom(32);
        learn.setBounds(buttons.removeFromLeft(126).reduced(2, 0));
        useSetup.setBounds(buttons.removeFromLeft(166).reduced(2, 0));
        more.setBounds(buttons.removeFromLeft(86).reduced(2, 0));
        status.setBounds(buttons);
        detail.setBounds(area.removeFromBottom(45));
        selection.setBounds(area.removeFromBottom(26));
        area.removeFromBottom(6);
        table.setBounds(area);
        empty.setBounds(area.withTrimmedTop(table.getHeaderHeight()).reduced(16));
        // Reserve room for a scrollbar so the final column is always readable.
        const int width = table.getWidth() - table.getViewport()->getScrollBarThickness() - 2;
        auto& header = table.getHeader();
        header.setColumnWidth(actionColumn, width * 25 / 100);
        header.setColumnWidth(setupColumn, width * 27 / 100);
        header.setColumnWidth(songColumn, width * 26 / 100);
        header.setColumnWidth(assignmentColumn, width - header.getColumnWidth(actionColumn)
                              - header.getColumnWidth(setupColumn) - header.getColumnWidth(songColumn));
    }

private:
    enum class Filter { mapped, overrides, all };
    enum Column { actionColumn = 1, setupColumn, songColumn, assignmentColumn };
    enum class Assignment { unmapped, inherited, overridden, disabled };

    struct Row {
        StageControl action = StageControl::foh;
        int strip = -1;
        juce::String name;
        juce::String setupMapping;
        juce::String songMapping;
        Assignment assignment = Assignment::unmapped;
        bool available = true;
        std::optional<InventoryEntry> inventory;

        bool isMapped() const {
            return inventory ? inventory->scope != MappingScope::configuration && inventory->mapping.isNotEmpty()
                             : assignment != Assignment::unmapped;
        }

        bool hasShared() const { return setupMapping.isNotEmpty(); }
        bool hasOverride() const {
            return assignment == Assignment::overridden || assignment == Assignment::disabled;
        }

        juce::String assignmentText() const {
            if (inventory) {
                switch (inventory->scope) {
                    case MappingScope::app:
                        return isMapped() ? "App-wide / " + inventory->mapping : "App-wide";
                    case MappingScope::setup:
                        return "Stage Setup input";
                    case MappingScope::song:
                        return isMapped() ? "Song mapping" : "Not mapped";
                    case MappingScope::instrument:
                        return isMapped() ? "Instrument mapping" : "Not mapped";
                    case MappingScope::configuration:
                        return "Learn in editor";
                }
            }
            switch (assignment) {
                case Assignment::inherited:  return "Inherits setup";
                case Assignment::overridden: return "Song override";
                case Assignment::disabled:   return "Disabled for this song";
                case Assignment::unmapped:   return "Not mapped";
            }
            return {};
        }
    };

    int getNumRows() override { return static_cast<int>(rows.size()); }

    void paintRowBackground(juce::Graphics& g, int number, int width, int height, bool selected) override {
        const auto& theme = ThemeManager::getInstance().active();
        if (selected)
            g.fillAll(theme.sunken.interpolatedWith(theme.accent, 0.24f));
        else if (number % 2 != 0)
            g.fillAll(theme.sunken.interpolatedWith(theme.panel, 0.5f));
        g.setColour(theme.border);
        g.drawHorizontalLine(height - 1, 0.0f, static_cast<float>(width));
    }

    void paintCell(juce::Graphics& g, int, int, int width, int height, bool) override {
        g.setColour(ThemeManager::get(Theme::Role::border));
        g.drawVerticalLine(width - 1, 0.0f, static_cast<float>(height));
    }

    juce::Component* refreshComponentForCell(int number, int column, bool,
                                             juce::Component* existing) override {
        auto* label = static_cast<juce::Label*>(existing);
        if (label == nullptr) {
            label = new juce::Label;
            label->setInterceptsMouseClicks(false, false);
            label->setJustificationType(juce::Justification::centredLeft);
            label->setBorderSize(juce::BorderSize<int>(2, 8, 2, 8));
            label->setFont(juce::FontOptions(14.0f));
            label->setMinimumHorizontalScale(0.9f);
        }
        const auto value = getCellTooltip(number, column);
        const auto role = value == juce::String::fromUTF8("—") ? Theme::Role::textDim : Theme::Role::text;
        label->setColour(juce::Label::textColourId, ThemeManager::get(role));
        label->setText(value, juce::dontSendNotification);
        return label;
    }

    juce::String getCellTooltip(int number, int column) override {
        if (!juce::isPositiveAndBelow(number, getNumRows()))
            return {};
        const auto& row = rows[static_cast<size_t>(number)];
        switch (column) {
            case actionColumn:     return row.name + (row.available ? "" : " (unavailable)");
            case setupColumn:      return row.hasShared() ? row.setupMapping : juce::String::fromUTF8("—");
            case songColumn:       return row.songMapping.isNotEmpty() ? row.songMapping : juce::String::fromUTF8("—");
            case assignmentColumn: return row.assignmentText();
        }
        return {};
    }

    void selectedRowsChanged(int) override { updateSelection(); }

    const Row* selected() const {
        const auto index = table.getSelectedRow();
        return juce::isPositiveAndBelow(index, static_cast<int>(rows.size()))
            ? &rows[static_cast<size_t>(index)] : nullptr;
    }

    static juce::String describe(const StageSetupProfile& setup, const StageControlBinding& binding,
                                 const juce::StringArray& connectedDevices) {
        const auto role = std::find_if(setup.bindings.begin(), setup.bindings.end(), [&](const auto& candidate) {
            return candidate.aliasName.equalsIgnoreCase(binding.role);
        });
        juce::String deviceStatus;
        if (role == setup.bindings.end() || role->physicalDeviceName.isEmpty())
            deviceStatus = " (unassigned)";
        else if (!connectedDevices.contains(role->physicalDeviceName, true))
            deviceStatus = " (disconnected)";
        return binding.role + deviceStatus
            + (binding.gesture == StageGesture::note ? " / Note " : " / CC ") + juce::String(binding.cc)
            + (binding.channel == 0 ? " / any channel" : " / ch " + juce::String(binding.channel))
            + (binding.follow ? " / Follow CC" : "");
    }

    void rebuild() {
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        setupContext.setText(juce::String::fromUTF8("Setup  ·  ") + setup.name, juce::dontSendNotification);
        const auto name = callbacks.songName ? callbacks.songName() : juce::String{};
        songContext.setText(juce::String::fromUTF8("Song  ·  ") + (name.isNotEmpty() ? name : "Untitled song"), juce::dontSendNotification);
        const auto song = manager.getSongControlOverrides();
        juce::StringArray devices;
        for (const auto& device : juce::MidiInput::getAvailableDevices())
            devices.add(device.name);

        allRows.clear();
        for (const auto& action : stageActions) {
            const int begin = action.needsStrip ? 1 : -1;
            const int end = action.needsStrip ? callbacks.stripLimit() : 0;
            for (int strip = begin; strip < end; ++strip) {
                const auto matches = [&](const auto& binding) {
                    return binding.action == action.action && binding.strip == strip;
                };
                const auto shared = std::find_if(setup.controls.begin(), setup.controls.end(), matches);
                const auto local = std::find_if(song.begin(), song.end(), matches);
                Row row{action.action, strip, juce::String(action.group) + " / " + action.label, {}, {}};
                if (strip > 0)
                    row.name += " / " + juce::String(strip) + " " + callbacks.stripName(strip);
                row.available = callbacks.available(action.action, strip);
                if (shared != setup.controls.end()) {
                    row.setupMapping = describe(setup, *shared, devices);
                    row.assignment = Assignment::inherited;
                }
                const int legacy = callbacks.legacyMixerCC(action.action, strip);
                if (local != song.end() || legacy != -1) {
                    const bool disabled = local != song.end() ? local->disabled : legacy < 0;
                    row.assignment = disabled ? Assignment::disabled : Assignment::overridden;
                    row.songMapping = disabled ? "Disabled"
                        : local != song.end() ? describe(setup, *local, devices)
                                             : "CC " + juce::String(legacy) + " (saved in song)";
                }
                allRows.push_back(std::move(row));
            }
        }
        if (callbacks.inventory) {
            for (auto& entry : callbacks.inventory()) {
                Row row;
                row.name = entry.name;
                if (entry.scope == MappingScope::setup)
                    row.setupMapping = entry.mapping;
                if (entry.scope == MappingScope::song || entry.scope == MappingScope::instrument)
                    row.songMapping = entry.mapping;
                row.inventory = std::move(entry);
                allRows.push_back(std::move(row));
            }
        }
        if (!filter) {
            const auto mapped = std::any_of(allRows.begin(), allRows.end(), [](const auto& row) {
                return row.isMapped();
            });
            filter = mapped ? Filter::mapped : Filter::all;
            filters[static_cast<size_t>(*filter)].setToggleState(true, juce::dontSendNotification);
        }
        applyFilter();
    }

    void applyFilter() {
        const auto* current = selected();
        const std::optional<Row> previous = current ? std::optional<Row>(*current) : std::nullopt;
        rows.clear();
        int previousRow = -1;
        const auto query = search.getText().trim();
        for (const auto& row : allRows) {
            if ((*filter == Filter::mapped && !row.isMapped())
                || (*filter == Filter::overrides && !row.hasOverride()))
                continue;
            if (query.isNotEmpty()
                && !(row.name + " " + row.setupMapping + " " + row.songMapping + " " + row.assignmentText()
                     + (row.inventory ? " " + row.inventory->location : juce::String{})).containsIgnoreCase(query))
                continue;
            if (previous && (row.inventory ? previous->inventory && previous->name == row.name
                                           : !previous->inventory && previous->action == row.action
                                               && previous->strip == row.strip))
                previousRow = static_cast<int>(rows.size());
            rows.push_back(row);
        }

        table.updateContent();
        if (previousRow >= 0)
            table.selectRow(previousRow, true);
        else
            table.deselectAllRows();
        table.repaint();
        empty.setText(query.isNotEmpty() ? "No matching actions in this view."
                      : *filter == Filter::overrides ? "No song overrides. Use Mapped to see shared mappings."
                                                     : "No mappings yet. Choose All actions to learn MIDI.",
                      juce::dontSendNotification);
        empty.setVisible(rows.empty());
        updateSelection();
    }

    void updateSelection() {
        const auto* row = selected();
        const bool canEdit = row && !row->inventory;
        learn.setEnabled(canEdit || MidiLearnBus::getInstance().isArmedForOwner(this));
        useSetup.setButtonText(row && !row->hasShared() ? "Clear song mapping" : "Use Stage Setup");
        useSetup.setVisible(row && row->hasOverride());
        more.setEnabled(canEdit);
        selection.setText(row ? row->name : "Select an action", juce::dontSendNotification);
        juce::String explanation;
        if (row && row->inventory) {
            explanation = row->inventory->location;
            if (row->inventory->mapping.isNotEmpty())
                explanation += "\n" + row->inventory->mapping;
        } else if (row) {
            switch (row->assignment) {
                case Assignment::inherited:
                    explanation = juce::String::fromUTF8("Uses Stage Setup mapping  ·  ") + row->setupMapping;
                    break;
                case Assignment::overridden:
                    explanation = "This song uses " + row->songMapping;
                    break;
                case Assignment::disabled:
                    explanation = "MIDI is disabled for this action in this song.";
                    break;
                case Assignment::unmapped:
                    explanation = "Learn MIDI to assign a control.";
                    break;
            }
            if (row->hasOverride() && row->hasShared())
                explanation += juce::String::fromUTF8("\nShared mapping  ·  ") + row->setupMapping;
            if (!row->available)
                explanation += "\nUnavailable in this song until a backing track is attached to this strip.";
        } else {
            explanation = "Select a row to see its MIDI assignment or learn a control.";
        }
        detail.setText(explanation, juce::dontSendNotification);
    }

    void beginLearn() {
        if (MidiLearnBus::getInstance().isArmedForOwner(this)) {
            MidiLearnBus::getInstance().disarmIfOwner(this);
            learn.setButtonText(juce::String::fromUTF8("Learn MIDI…"));
            status.setText("MIDI Learn cancelled.", juce::dontSendNotification);
            updateSelection();
            return;
        }
        const auto row = selected();
        if (!row || row->inventory)
            return;
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        const auto generation = manager.getSongControlGeneration();
        const int count = static_cast<int>(setup.bindings.size());
        if (std::none_of(setup.bindings.begin(), setup.bindings.end(), [](const auto& role) {
            return role.physicalDeviceName.isNotEmpty();
        })) {
            status.setText("Assign a MIDI device to a role in Stage Setup first.", juce::dontSendNotification);
            return;
        }
        const auto choicesForScope = [&](int firstId) {
            if (!stageAction(row->action).allowsFollow)
                return stageControlSourceMenu(setup, firstId);
            juce::PopupMenu choices;
            choices.addSubMenu("Press to toggle", stageControlSourceMenu(setup, firstId));
            choices.addSubMenu("Follow CC", stageControlSourceMenu(setup, firstId + count));
            return choices;
        };
        juce::PopupMenu menu;
        menu.addSubMenu("Stage Setup", choicesForScope(1));
        menu.addSubMenu("This song", choicesForScope(1 + 2 * count));
        juce::Component::SafePointer<StageControlsPanel> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&learn),
            [safe, row = *row, setup, generation, count](int choice) {
                if (safe == nullptr || choice <= 0)
                    return;
                const bool song = choice > 2 * count;
                const auto mapping = (choice - 1) % (2 * count);
                const auto isCurrent = [id = setup.id, generation, song] {
                    auto& manager = StageSetupManager::getInstance();
                    return manager.getActiveSetupId() == id
                        && (!song || manager.getSongControlGeneration() == generation);
                };
                if (!isCurrent())
                    return;
                safe->learn.setButtonText("Cancel Learn");
                safe->status.setText("Move a fader or press a button or pad to assign " + row.name + ".",
                                     juce::dontSendNotification);
                learnStageControl(*safe.getComponent(), setup, mapping % count, row.action, row.strip,
                    row.name, [safe, row, song](bool success) {
                        if (safe == nullptr)
                            return;
                        if (success && song)
                            safe->callbacks.inheritLegacyMixer(row.action, row.strip);
                        safe->learn.setButtonText(juce::String::fromUTF8("Learn MIDI…"));
                        safe->status.setText(success ? (song ? "Assigned. Save the song to keep this change."
                                                            : "Assignment saved to Stage Setup.")
                                                     : "Assignment could not be changed.",
                                             juce::dontSendNotification);
                        safe->rebuild();
                    }, mapping >= count, song, isCurrent);
            });
    }

    void showMore() {
        const auto* row = selected();
        if (!row || row->inventory)
            return;
        auto& manager = StageSetupManager::getInstance();
        const auto setupId = manager.getActiveSetupId();
        const auto generation = manager.getSongControlGeneration();
        juce::PopupMenu menu;
        menu.addItem(1, "Disable for this song", row->assignment != Assignment::disabled);
        menu.addItem(2, juce::String::fromUTF8("Remove shared mapping…"), row->hasShared());
        juce::Component::SafePointer<StageControlsPanel> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&more),
            [safe, row = *row, setupId, generation](int choice) {
                auto& manager = StageSetupManager::getInstance();
                if (safe == nullptr || manager.getActiveSetupId() != setupId)
                    return;
                if (choice == 1 && manager.getSongControlGeneration() == generation)
                    safe->editSongSelection(row, true);
                if (choice == 2)
                    safe->clearSharedSelection(row);
            });
    }

    void editSongSelection(const Row& row, bool disabled) {
        auto& manager = StageSetupManager::getInstance();
        StageControlBinding binding;
        binding.action = row.action;
        binding.strip = row.strip;
        binding.disabled = disabled;
        const bool success = manager.setSongControl(manager.getActiveSetupId(), binding);
        if (success)
            callbacks.inheritLegacyMixer(row.action, row.strip);
        const auto message = disabled ? "Disabled for this song. Save the song to keep this change."
            : row.hasShared() ? "Using the Stage Setup mapping. Save the song to keep this change."
                             : "Song mapping cleared. Save the song to keep this change.";
        status.setText(success ? message : "Assignment could not be changed.",
                       juce::dontSendNotification);
        rebuild();
    }

    void clearSharedSelection(const Row& row) {
        auto& manager = StageSetupManager::getInstance();
        const auto setup = manager.getActiveSetup();
        const auto previous = manager.getControl(row.action, row.strip);
        juce::Component::SafePointer<StageControlsPanel> safe(this);
        juce::AlertWindow::showAsync(juce::MessageBoxOptions()
            .withTitle("Remove shared mapping")
            .withMessage("Remove the shared mapping for " + row.name + " from " + setup.name
                         + "? This applies to every song using that setup.")
            .withButton("Remove mapping").withButton("Cancel").withAssociatedComponent(this),
            [safe, row, id = setup.id, previous](int result) {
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
            learn.setButtonText(juce::String::fromUTF8("Learn MIDI…"));
        rebuild();
    }

    Callbacks callbacks;
    std::vector<Row> allRows, rows;
    std::optional<Filter> filter;
    juce::TextEditor search;
    juce::TableListBox table;
    juce::Label setupContext, songContext, empty, selection, detail, status;
    std::array<juce::TextButton, 3> filters{
        juce::TextButton{"Mapped"}, juce::TextButton{"Song overrides"}, juce::TextButton{"All actions"}};
    juce::TextButton learn{juce::String::fromUTF8("Learn MIDI…")}, useSetup{"Use Stage Setup"}, more{juce::String::fromUTF8("More…")},
        profiles{"Fader profiles / import"};
};

} // namespace Fanfare
