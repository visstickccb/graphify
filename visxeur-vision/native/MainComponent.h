#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Display.h"
#include "Theme.h"
#include "Glass.h"

namespace ui
{
struct Editor;
struct ProfilesPanel;
struct ShotsPanel;
struct Status;
}

// Root component: own title bar, profiles on the left, sliders in the middle, game screenshots on the right.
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
    void changed(int id, float value);
    void select(const juce::String& name);
    void setActive(bool on);
    void apply();
    void askUnlock();
    juce::StringArray devices() const;
    void showScreens();
    void monitorMenu();
    void addMenu();
    void profileMenu(const juce::String& name);
    void exportProfile(const juce::String& name);
    void importProfile();
    void importShots();
    juce::StringArray names() const;
    vv::Values valuesOf(const juce::String& name) const;
    std::pair<juce::String, vv::Values>* findUser(const juce::String& name);
    void save();
    void toggleMaximise();
    void dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                std::function<void(int, const juce::StringArray&)> done = {},
                const std::vector<std::pair<juce::String, juce::String>>& fields = {});

    vv::Display display;
    std::unique_ptr<juce::PropertiesFile> props;
    vv::Values values, custom;                                // custom: the "Personnalisé" profile
    std::vector<std::pair<juce::String, vv::Values>> user;    // profiles made with "+" or imported
    juce::String selected;
    juce::StringArray monitorsOff;                            // device names of the screens left out
    bool askedUnlock = false, previewDirty = true;
    int ticks = 0;

    juce::Image logo, aura;
    juce::Label brand, heading, sub;
    ui::CaptionButton minBtn { ui::CaptionButton::Kind::minimise }, maxBtn { ui::CaptionButton::Kind::maximise },
        closeBtn { ui::CaptionButton::Kind::close };
    ui::Pill power { "", ui::Pill::Look::grad }, screensBtn { "" };
    std::unique_ptr<ui::Status> status;
    std::unique_ptr<ui::ProfilesPanel> profiles;
    std::unique_ptr<ui::Editor> editor;
    std::unique_ptr<ui::ShotsPanel> shots;
    juce::Viewport editorView;
    std::unique_ptr<juce::FileChooser> chooser;

    juce::ComponentDragger dragger;
    bool dragging = false, maximised = false;
    juce::Rectangle<int> restoreBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
