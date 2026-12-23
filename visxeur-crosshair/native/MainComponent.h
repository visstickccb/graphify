#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Display.h"
#include "Theme.h"
#include "Glass.h"
#include "Forum.h"
#include "Account.h"

namespace ui
{
struct Editor;
struct ProfilesPanel;
struct PreviewPanel;
struct Status;
struct KeysPage;
}

// Root component: own title bar, crosshairs on the left, settings in the middle, live preview on the right.
class MainComponent : public juce::Component, private juce::Timer
{
public:
    // shared: VX Optic's account, when this is its "Réticule" tab instead of an app of its own (../../visxeur-vision/native/CrossPage.cpp)
    explicit MainComponent(vx::Account* shared = nullptr);
    ~MainComponent() override;

    void applyAccount();
    void setActive(bool on);
    bool isOn() const { return display.isOn(); }
    juce::PropertiesFile& settings() { save(); return *props; }
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void changed(int id, float value);
    void select(const juce::String& name);
    void apply();
    void dynamicTick();
    void pickImage();
    bool loadImage(const juce::File& file);
    bool shapeAllowed(int shape) const;
    vv::Values shown() const;
    void hideToTray();
    void showWindow();
    void trayMenu();
    void linkGame(const juce::String& profile);
    void watchGames();
    juce::StringArray devices() const;
    void showScreens();
    void monitorMenu();
    void addMenu();
    void profileMenu(const juce::String& name);
    void exportProfile(const juce::String& name);
    void importProfile();
    void selectTab(int index);
    void accountMenu();
    void askPremium(const juce::String& why);
    void forumRefresh();
    void forumShare();
    void forumInstall(int id, const juce::String& title);
    void forumDelete(int id, const juce::String& title);
    void checkUpdate(bool manual);
    void downloadUpdate(const juce::String& url, const juce::String& version);
    juce::StringArray names() const;
    vv::Values valuesOf(const juce::String& name) const;
    std::pair<juce::String, vv::Values>* findUser(const juce::String& name);
    void save();
    void toggleMaximise();
    void dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                std::function<void(int, const juce::StringArray&)> done = {},
                const std::vector<std::pair<juce::String, juce::String>>& fields = {});

    void loadGames();
    bool standaloneRunning() const;

    vv::Display display;
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<vx::Account> ownAccount;
    vx::Account* account;  // the Visxeur account, shared with Visxeur Audio: same site, same Premium role
    const bool embedded;
    vv::Values values, custom;                                // custom: the "Personnalisé" profile
    std::vector<std::pair<juce::String, vv::Values>> user;    // profiles made with "+" or imported
    juce::String selected;
    juce::StringArray monitorsOff;                            // device names of the screens left out
    juce::String updateUrl, updateVersion;  // set when GitHub has a newer VX Cross release
    bool updateBusy = false;
    juce::TimedCallback updateTimer { [this] { checkUpdate(false); } };
    int ticks = 0;
    juce::TimedCallback fast { [this] { dynamicTick(); } };  // only while the crosshair is dynamic
    float spreadK = 0;  // 0: closed, 1: fully open

    juce::Image logo, aura;
    juce::Label brand, heading, sub;
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    ui::Pill power { "", ui::Pill::Look::grad }, screensBtn { "" }, accountBtn { ui::tx("Se connecter"), ui::Pill::Look::grad },
        tabSettings { ui::tx("Réglages"), ui::Pill::Look::chan }, tabForum { "Forum", ui::Pill::Look::chan }, tabKeys { ui::tx("Raccourcis"), ui::Pill::Look::chan },
        updateBtn { juce::String::fromUTF8("\u21bb"), ui::Pill::Look::grad };
    int tab = 0;
    std::unique_ptr<ui::ForumPage> forumPage;
    std::unique_ptr<ui::KeysPage> keysPage;
    std::map<juce::String, bool> keyHeld;  // hotkeys already down at the last poll
    void pollKeys();
    void refreshKeyActions();
    std::unique_ptr<ui::Status> status;
    std::unique_ptr<ui::ProfilesPanel> profiles;
    std::unique_ptr<ui::Editor> editor;
    std::unique_ptr<ui::PreviewPanel> preview;
    juce::Viewport editorView;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::SystemTrayIconComponent> tray;
    bool toldTray = false;
    std::map<juce::String, juce::String> games;  // game exe (lower case) -> profile, Premium
    juce::String gameOn, beforeGame;               // game whose profile is on, and the profile it replaced
    bool beforeOn = false;

    juce::ComponentDragger dragger;
    bool dragging = false, maximised = false;
    juce::Rectangle<int> restoreBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
