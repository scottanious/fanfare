#pragma once

#include <JuceHeader.h>
#include "AppSettings.h"
#include "GigNotepadComponent.h"
#include "ThemeManager.h"

class GigNotepadWindow : public juce::DocumentWindow {
public:
    GigNotepadWindow(FanfareEngine& engine, juce::Component& owner,
                     std::function<void(int)> openBackingPlayer)
        : DocumentWindow("Fanfare Gig Notepad & PDF Charts",
                         ThemeManager::get(Theme::Role::panel),
                         DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar(true);
        setResizable(true, false);
        setResizeLimits(400, 300, 8192, 8192);

        setContentOwned(new GigNotepadComponent(engine, std::move(openBackingPlayer)), false);

#if JUCE_MAC
        installMacWindowControls(owner);
#endif

        const auto state = Fanfare::AppSettings::getInstance().getString("gigNotepadWindowState");
        if (state.isEmpty() || !restoreWindowStateFromString(state))
            centreAroundComponent(&owner, 650, 520);
    }

    ~GigNotepadWindow() override {
        if (isVisible())
            saveWindowPosition();
#if JUCE_MAC
        removeMacWindowControls();
#endif
        clearContentComponent();
    }

    void showWindow() {
        setVisible(true);
        setMinimised(false);
        toFront(true);
    }

    void closeButtonPressed() override {
        saveWindowPosition();
        if (isFullScreen())
            setFullScreen(false);
        setVisible(false);
    }

    void nextPdfPage() {
        if (isShowing() && !isMinimised())
            static_cast<GigNotepadComponent*>(getContentComponent())->nextPdfPage();
    }
    void prevPdfPage() {
        if (isShowing() && !isMinimised())
            static_cast<GigNotepadComponent*>(getContentComponent())->prevPdfPage();
    }

private:
#if JUCE_MAC
    void installMacWindowControls(juce::Component& owner);
    void removeMacWindowControls();
    void* macWindowControls = nullptr;
#endif

    void saveWindowPosition() {
        const auto state = getWindowStateAsString();
        Fanfare::AppSettings::getInstance().setString("gigNotepadWindowState",
                                                      state.startsWith("fs ") ? state.substring(3) : state);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GigNotepadWindow)
};
