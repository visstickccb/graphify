#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Mods.h"
#include "Theme.h"
#include "Glass.h"
#include "DeskClock.h"

namespace ui { struct ModList; }

// Root component: own title bar with the four category tabs, the mods of the chosen category below.
class MainComponent : public juce::Component, private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void toggle(const vm::Mod& m);
    void selectTab(int index);
    void refresh();
    void saveStore();
    void undoAll();
    void hideToTray();
    void showWindow();
    void trayMenu();
    void toggleMaximise();
    void checkUpdate(bool manual);
    void downloadUpdate(const juce::String& url, const juce::String& version);
    void dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                std::function<void(int)> done = {});

    std::unique_ptr<juce::PropertiesFile> props;
    vm::Store store;
    bool needRestart = false;
    juce::String updateUrl, updateVersion;  // set when GitHub has a newer VX Core release
    DeskClock clock;
    juce::TimedCallback relayout { [this] { relayout.stopTimer(); applyTaskbar(); } };  // waits for Explorer's burst of changes to end
    juce::TimedCallback minute { [this] { clockTick(); } };
    void applyTaskbar();
    void clockTick();
    // Dock glass: the rim and the hover glow drawn over the taskbar island (the island itself is Explorer's window)
    vm::Dock dock;
    Layered glass { true };
    int hover = -1, shown = -1, slowTicks = 0;
    float hoverK = 0;  // 0..1, eases in when the mouse arrives on an app
    juce::Image icons;  // a copy of the app icons, taken with the mouse away: the hovered one is drawn lifted from it
    int iconsX = 0, iconsY = 0;
    juce::TimedCallback grabIcons { [this] { grabIcons.stopTimer(); takeIcons(); } };
    void takeIcons();
    bool glassHidden = false;
    juce::TimedCallback mouse { [this] { mouseTick(); } };
    void mouseTick();
    void drawGlass();
    bool updateBusy = false;
    int tab = 0;

    juce::Image logo, aura;
    juce::Label brand, heading, sub;
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    ui::Pill restartBtn { juce::String(), ui::Pill::Look::grad }, undoBtn { juce::String() },
        updateBtn { juce::String::fromUTF8("↻"), ui::Pill::Look::grad };
    std::vector<std::unique_ptr<ui::Pill>> tabs;
    std::unique_ptr<ui::ModList> list;
    juce::Viewport listView;
    std::unique_ptr<juce::SystemTrayIconComponent> tray;
    bool toldTray = false;

    juce::ComponentDragger dragger;
    bool dragging = false, maximised = false;
    juce::Rectangle<int> restoreBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
