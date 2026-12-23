#include "MainComponent.h"
#include "English.h"
#include "BinaryData.h"
#include "Platform.h"

class VisxeurApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Visxeur Audio"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // After an in-app update the new exe starts while the old one is still closing
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated"); }

    void initialise(const juce::String& commandLine) override
    {
        if (commandLine.contains("--voice-test"))  // the build machine: Windows' voices listed, the first one reads a sentence
        {
            const auto all = vx::speakers();
            std::vector<int16_t> pcm;
            const bool said = vx::speak("Bonjour, je parle dans ton micro.", all.empty() ? "" : all.front().id, pcm);
            double sum = 0;
            for (auto x : pcm) sum += (double) x * x;
            const auto level = pcm.empty() ? 0.0 : std::sqrt(sum / (double) pcm.size());
            juce::StringArray lines;
            for (auto& s : all) lines.add(juce::String::fromUTF8(s.name.c_str()));
            lines.add(juce::String(said ? "said " : "failed ") + juce::String((double) pcm.size() / 48000.0, 2) + " s, level " + juce::String(level, 0));
            juce::File::getCurrentWorkingDirectory().getChildFile("voice-test.txt").replaceWithText(lines.joinIntoString("\n"));
            setApplicationReturnValue(said && pcm.size() > 48000 && level > 200 ? 0 : 1);
            quit();
            return;
        }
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
