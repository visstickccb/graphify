#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Mods.h"
#include "Theme.h"
#include "Glass.h"
#include "DeskClock.h"
#include "Layered.h"
#include "TopBar.h"
#include "Forum.h"
#include "Account.h"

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
    void setMods(const std::vector<std::pair<const vm::Mod*, bool>>& changes);  // several mods at once (profiles, forum), side effects once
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
                std::function<void(int, const juce::StringArray&)> done = {},
                const std::vector<std::pair<juce::String, juce::String>>& fields = {});

    std::unique_ptr<juce::PropertiesFile> props;
    vm::Store store;
    bool needRestart = false;
    juce::String updateUrl, updateVersion;  // set when GitHub has a newer VX Core release
    DeskClock clock;
    juce::TimedCallback relayout { [this] { relayout.stopTimer(); applyTaskbar(); } };  // waits for Explorer's burst of changes to end
    juce::TimedCallback minute { [this] { clockTick(); } };
    void applyTaskbar();
    void clockTick();
    // Dock: the glass islands are drawn once per layout; the app icons that rise and grow under the mouse are copies of the
    // taskbar's own icons (taken while the mouse is away) shown in a second small window, redrawn only while they move.
    vm::Dock dock;
    Layered glass { true }, lift { true };
    juce::Image icons;                    // the strip of icons as Windows draws it
    int iconsX = 0, iconsY = 0;
    std::vector<juce::Image> sprites;     // one per app button, feathered
    std::vector<float> grow, goal;        // 0..1 magnification of each button, and where it is heading
    std::vector<double> bounceAt;         // when each button was last clicked (ms), for the little jump
    double lastFrame = 0;
    bool liftShown = false, wasDown = false, glassHidden = false, tucked = false;  // tucked: the auto-hidden taskbar is away
    int slowTicks = 0, trimCount = 0;
    juce::TimedCallback grabIcons { [this] { grabIcons.stopTimer(); takeIcons(); } };
    juce::TimedCallback mouse { [this] { mouseTick(); } };
    void takeIcons();
    void mouseTick();
    void drawGlass();
    void drawLift(double now);
    void updateMouse();
    void setRate(int ms) { if (mouse.getTimerInterval() != ms) mouse.startTimer(ms); }
    TopBar topbar;
    // Style: the two colours of the dock and the top bar, and how much the icons grow under the mouse
    int style = 0, loupe = 2, dockSize = 1;   // style 5: the free colour
    juce::Colour custom { 0xffff3d9a };
    void pickColour();
    void applyStyle();
    void profile(bool mac);
    // Visxeur account (the same as the other apps) and the forum of styles, Premium like theirs
    std::unique_ptr<vx::Account> account;
    std::unique_ptr<ui::ForumPage> forumPage;
    void applyAccount();
    void accountMenu();
    void askPremium(const juce::String& why);
    void forumRefresh();
    void forumShare();
    void forumInstall(int id, const juce::String& title);
    void forumDelete(int id, const juce::String& title);
    juce::Colour styleA() const;
    juce::Colour styleB() const;
    void styleMenu();
    juce::Image liftImg;  // kept between frames: only the pixels are cleared
    bool updateBusy = false;
    juce::TimedCallback updateTimer { [this] { checkUpdate(false); } };
    int tab = 0;

    juce::Image logo, aura;
    juce::Label brand, heading, sub;
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    ui::Pill restartBtn { juce::String(), ui::Pill::Look::grad }, undoBtn { juce::String() },
        updateBtn { juce::String::fromUTF8("↻"), ui::Pill::Look::grad }, styleBtn { juce::String() },
        accountBtn { "Se connecter", ui::Pill::Look::grad };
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
