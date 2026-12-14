#include "GigNotepadWindow.h"

#import <AppKit/AppKit.h>

namespace {
NSWindow* getNativeWindow(juce::Component& component) {
    if (auto* peer = component.getPeer())
        return [(NSView*)peer->getNativeHandle() window];

    return nil;
}
}

@interface FanfareNotepadWindowControls : NSObject {
@public
    NSWindow* window;
    id keyMonitor;
@private
    NSRect frameBeforeZoom;
    NSRect zoomedFrame;
}
- (void)zoomToWorkArea:(id)sender;
@end

@implementation FanfareNotepadWindowControls

- (void)zoomToWorkArea:(id)sender {
    NSScreen* screen = window.screen;
    if (screen == nil)
        return;

    auto workArea = screen.visibleFrame;
    if ([NSScreen screensHaveSeparateSpaces] || screen == NSScreen.screens.firstObject) {
        // Keep the title bar below the menu even when the menu bar auto-hides.
        const auto menuBottom = NSMaxY(screen.frame) - NSStatusBar.systemStatusBar.thickness;
        workArea.size.height = juce::jmin(NSMaxY(workArea), menuBottom) - NSMinY(workArea);
    }
    if (NSEqualRects(window.frame, zoomedFrame) && NSContainsRect(workArea, frameBeforeZoom)) {
        [window setFrame:frameBeforeZoom display:YES animate:YES];
        zoomedFrame = NSZeroRect;
    } else {
        frameBeforeZoom = window.frame;
        [window setFrame:workArea display:YES animate:YES];
        zoomedFrame = window.frame;
    }
}

@end

void GigNotepadWindow::installMacWindowControls(juce::Component& owner) {
    auto* chart = getNativeWindow(*this);
    if (chart == nil)
        return;

    auto* controls = [[FanfareNotepadWindowControls alloc] init];
    macWindowControls = controls;
    controls->window = chart;

    // Keep the chart on the same desktop as the mixer when using the green button.
    chart.collectionBehavior = NSWindowCollectionBehaviorFullScreenNone
                              | NSWindowCollectionBehaviorParticipatesInCycle;
    auto* zoomButton = [chart standardWindowButton:NSWindowZoomButton];
    zoomButton.target = controls;
    zoomButton.action = @selector(zoomToWorkArea:);

    const juce::Component::SafePointer<juce::Component> mixerOwner(&owner);
    controls->keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
        handler:^NSEvent*(NSEvent* event) {
            const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand
                | NSEventModifierFlagShift | NSEventModifierFlagOption | NSEventModifierFlagControl);
            if (modifiers != NSEventModifierFlagCommand)
                return event;

            auto* focused = NSApp.keyWindow;
            auto* key = event.charactersIgnoringModifiers.lowercaseString;
            if (focused == chart && [key isEqualToString:@"w"]) {
                [chart performClose:nil];
                return nil;
            }

            if (![key isEqualToString:@"`"] || !chart.isVisible || chart.isMiniaturized)
                return event;

            auto* mixerComponent = mixerOwner.getComponent();
            auto* mixer = mixerComponent != nullptr ? getNativeWindow(*mixerComponent) : nil;
            if (mixer == nil || !mixer.isVisible || mixer.isMiniaturized)
                return event;

            if (focused == chart) {
                [mixer makeKeyAndOrderFront:nil];
                return nil;
            }
            if (focused == mixer) {
                [chart makeKeyAndOrderFront:nil];
                return nil;
            }

            return event;
        }];
}

void GigNotepadWindow::removeMacWindowControls() {
    auto* controls = (FanfareNotepadWindowControls*)macWindowControls;
    if (controls == nil)
        return;

    if (controls->keyMonitor != nil)
        [NSEvent removeMonitor:controls->keyMonitor];

    auto* zoomButton = [controls->window standardWindowButton:NSWindowZoomButton];
    zoomButton.target = nil;
    zoomButton.action = nullptr;
    [controls release];
}
