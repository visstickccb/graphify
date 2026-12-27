#include "MainComponent.h"
#include "FpsMeter.h"
#include "English.h"
#include "Macros.h"
#include "Live.h"
#include "PointerPage.h"
#include "Tuning.h"
#include "WordTest.h"

class VisionApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "VX Optic"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // two copies would fight over the screen's ramp; an update starts the new one while the old one (filter already off) quits
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated") || getCommandLineParameters().contains("--live") || getCommandLineParameters().contains("--overclock"); }

    void initialise(const juce::String& commandLine) override
    {
        if (commandLine.contains("--live"))  // started by the app itself: the window that live programs film (Live.h)
        {
            setApplicationReturnValue(vv::liveWindow());
            quit();
            return;
        }
        if (commandLine.contains("--overclock"))  // again by itself, as administrator: changes the card, and changes it back if nobody answers (Tuning.h)
        {
            setApplicationReturnValue(vv::TuneTrial::helper(commandLine));
            quit();
            return;
        }
        if (commandLine.contains("--tune-test"))  // the build machine: that second VX Optic, without a card to change
        {
            const auto report = vv::TuneTrial::selfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("tune-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        if (commandLine.contains("--clip-test"))  // the build machine: writes a clip and reads it back, no window
        {
            const auto dir = juce::File::getCurrentWorkingDirectory();
            juce::FileLogger log(dir.getChildFile("clip-test.txt"), {}, 0);  // with what the tests measured
            juce::Logger::setCurrentLogger(&log);
            const auto error = vv::clipSelfTest(dir.getChildFile("clip-test.mp4"));
            juce::Logger::setCurrentLogger(nullptr);
            log.logMessage(error.isEmpty() ? "ok" : error);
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
        if (commandLine.contains("--fps-test"))  // again: 30 pictures a second and one freeze, are they counted right?
        {
            const auto report = vv::fpsSelfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("fps-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        if (commandLine.contains("--pointer-test"))  // again: the mouse pointer, put then given back
        {
            const auto report = vv::pointerSelfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("pointer-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        if (commandLine.contains("--pc-test"))  // again: the "Performance" tab's settings, on then off
        {
            const auto report = pcSelfTest();
            juce::File::getCurrentWorkingDirectory().getChildFile("pc-test.txt").replaceWithText(report);
            setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
            quit();
            return;
        }
        if (const auto args = juce::StringArray::fromTokens(commandLine, true); args.contains("--word-test"))  // again: the word that keeps the clip, through a real microphone
        {
            wordTest = std::make_unique<WordTest>(juce::File::getCurrentWorkingDirectory().getChildFile(args[args.indexOf("--word-test") + 1].unquoted()), [this](const juce::String& report)
            {
                juce::File::getCurrentWorkingDirectory().getChildFile("word-test.txt").replaceWithText(report);
                setApplicationReturnValue(report.contains("FAILED") ? 1 : 0);
                quit();
            });
            return;
        }
        if (commandLine.contains("--crash-test"))  // again: dies on purpose, its report must name this very function (tests/crash.py)
        {
            vx::Account::installCrashHandler();
            volatile int* nowhere = nullptr;
            *nowhere = 1;
        }
        vv::useScreenCard();
        // Started by Windows at login ("Application automatique"): filter on, straight to the tray icon
        window = std::make_unique<MainWindow>(getApplicationName(), !commandLine.contains("--minimized"));
        if (commandLine.contains("--fluid-test")) dynamic_cast<MainComponent*>(window->getContentComponent())->playAlone();
        if (commandLine.contains("--mic")) dynamic_cast<MainComponent*>(window->getContentComponent())->micIsBack();
    }

    void shutdown() override { wordTest = nullptr; window = nullptr; }  // MainComponent's destructor takes the filter off the screen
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
        MainWindow(juce::String name, bool open) : DocumentWindow(name, juce::Colours::black, 0)
        {
            setUsingNativeTitleBar(false);
            setTitleBarHeight(0);
            setIcon(ui::smallLogo());
            setContentOwned(new MainComponent(), false);
            setResizable(true, false);
            setResizeLimits(1000, 600, 4000, 3000);
            const auto screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;  // small laptops
            centreWithSize(juce::jmin(1320, screen.getWidth()), juce::jmin(840, screen.getHeight()));
            if (open) setVisible(true);
            else tell();
        }

        // Back from the tray, where it had no window left (MainComponent::windowShown)
        void setVisible(bool on) override
        {
            if (on && !isOnDesktop())
            {
                addToDesktop();
                if (!juce::Desktop::getInstance().getDisplays().getRectangleList(true).intersectsRectangle(getBounds())) centreWithSize(getWidth(), getHeight());  // its screen is gone
            }
            DocumentWindow::setVisible(on);
        }
        void visibilityChanged() override { DocumentWindow::visibilityChanged(); tell(); }
        void minimisationStateChanged(bool) override { tell(); }
        void activeWindowStatusChanged() override { DocumentWindow::activeWindowStatusChanged(); vv::lowFootprint(!isActiveWindow()); }
        void tell()
        {
            const bool shown = isVisible() && !isMinimised();
            vv::lowFootprint(!shown);
            if (auto* m = dynamic_cast<MainComponent*>(getContentComponent())) m->windowShown(shown);
        }

        bool keyPressed(const juce::KeyPress& k) override { return getContentComponent()->keyPressed(k); }  // nothing clicked yet: Ctrl + V works all the same

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
    std::unique_ptr<WordTest> wordTest;
};

START_JUCE_APPLICATION(VisionApplication)
