#include "MainComponent.h"
#include "BinaryData.h"

class VisxeurApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Visxeur Audio"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // After an in-app update the new exe starts while the old one is still closing
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated"); }

    void initialise(const juce::String& commandLine) override
    {
        window = std::make_unique<MainWindow>(getApplicationName());
        // Started by Windows at login ("Au démarrage"): straight to the tray icon
        if (commandLine.contains("--minimized")) window->setVisible(false);
    }

    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }

    // A second launch brings the running window back instead of opening another mixer on the same devices
    void anotherInstanceStarted(const juce::String&) override
    {
        if (window != nullptr)
        {
            window->setVisible(true);
            window->setMinimised(false);
            window->toFront(true);
        }
    }

private:
    // Borderless window: MainComponent draws its own title bar (drag, minimise, maximise, close)
    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(juce::String name) : DocumentWindow(name, juce::Colours::black, 0)
        {
            setUsingNativeTitleBar(false);
            setTitleBarHeight(0);
            setIcon(juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize));
            auto* content = new MainComponent();
            setContentOwned(content, false);
            setResizable(true, false);
            setResizeLimits(1200, 720, 4000, 3000);
            centreWithSize(1300, 820);
            if (content->windowState().isNotEmpty()) restoreWindowStateFromString(content->windowState());
            setVisible(true);
            getContentComponent()->grabKeyboardFocus();
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(VisxeurApplication)
