#include "MainComponent.h"
#include "BinaryData.h"
#include "Macros.h"

class VisionApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "VX Optic"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // two copies would fight over the screen's ramp; an update starts the new one while the old one (filter already off) quits
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated"); }

    void initialise(const juce::String& commandLine) override
    {
        if (commandLine.contains("--clip-test"))  // the build machine: writes a clip and reads it back, no window
        {
            const auto dir = juce::File::getCurrentWorkingDirectory();
            const auto error = vv::clipSelfTest(dir.getChildFile("clip-test.mp4"));
            dir.getChildFile("clip-test.txt").replaceWithText(error.isEmpty() ? "ok" : error);
            setApplicationReturnValue(error.isEmpty() ? 0 : 1);
            quit();
            return;
        }
        if (commandLine.contains("--macro-test"))  // the build machine too: a real key in, the macro's real keys out
        {
            const auto report = vv::MacroRunner::selfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("macro-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        if (commandLine.contains("--eye-test"))  // again: how bright the screen really is
        {
            const auto report = vv::Eye::selfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("eye-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        window = std::make_unique<MainWindow>(getApplicationName());
        // Started by Windows at login ("Application automatique"): filter on, window hidden in the tray
        if (commandLine.contains("--minimized")) window->setVisible(false);  // straight to the tray icon
    }

    void shutdown() override { window = nullptr; }  // MainComponent's destructor takes the filter off the screen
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
            setResizeLimits(1000, 600, 4000, 3000);
            const auto screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;  // small laptops
            centreWithSize(juce::jmin(1320, screen.getWidth()), juce::jmin(840, screen.getHeight()));
            setVisible(true);
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(VisionApplication)
