#include "MainComponent.h"
#include "BinaryData.h"

// VX Core is only in French for now: no English table here, so nothing shows half translated
const std::unordered_map<std::string_view, const char*>& vxlang::englishTexts() { static const std::unordered_map<std::string_view, const char*> none; return none; }

class ModsApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "VX Core"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // one copy at a time; an update starts the new one while the old one quits
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated"); }

    void initialise(const juce::String& commandLine) override
    {
        window = std::make_unique<MainWindow>(getApplicationName());
        // Started by Windows at login ("Application automatique"): window hidden in the tray
        if (commandLine.contains("--minimized"))  // started with Windows: straight to the tray icon, memory handed back
        {
            window->setVisible(false);
            juce::MessageManager::callAsync([] { vm::trimMemory(); });
        }
    }

    void shutdown() override { window = nullptr; }  // MainComponent puts the taskbar icons back
    void systemRequestedQuit() override { quit(); }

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
    // Borderless window: MainComponent draws its own title bar
    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(juce::String name) : DocumentWindow(name, juce::Colours::black, 0)
        {
            setUsingNativeTitleBar(false);
            setTitleBarHeight(0);
            setIcon(juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize));
            setContentOwned(new MainComponent(), false);
            setResizable(true, false);
            setResizeLimits(1100, 640, 4000, 3000);
            centreWithSize(1240, 800);
            setVisible(true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(ModsApplication)
