#include "MainComponent.h"
#include "English.h"
#include "BinaryData.h"
#include "Platform.h"

class VisxeurApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "Visxeur Audio"; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    // After an in-app update the new exe starts while the old one is still closing; --apo works for the one on screen
    bool moreThanOneInstanceAllowed() override { return getCommandLineParameters().contains("--updated") || getCommandLineParameters().contains("--apo "); }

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
        if (commandLine.contains("--sound-test"))  // the build machine: two programs play 440 and 1000 Hz, each one is heard alone, then both
        {
            juce::StringArray lines { "programs:" };
            for (auto& p : vx::soundPrograms()) lines.add("  " + juce::String::fromUTF8(p.c_str()));
            bool ok = true;
            for (const char* who : { "NoteA.exe", "NoteB.exe", "*" })
            {
                vx::Memory memory;
                memory.listenTo(who);
                juce::Thread::sleep(3000);
                const auto state = (int) memory.state();
                const auto c = memory.take();
                const auto note = [&](double hz)
                {
                    double s = 0.0, k = 0.0;
                    for (int i = 0; c != nullptr && i < c->frames; ++i) { s += c->at(i, 0) * std::sin(2.0 * vx::kPi * hz * i / c->rate); k += c->at(i, 0) * std::cos(2.0 * vx::kPi * hz * i / c->rate); }
                    return c == nullptr ? 0.0 : 2.0 * std::sqrt(s * s + k * k) / c->frames;
                };
                const double a = note(440.0), b = note(1000.0);
                ok = ok && (who[0] == '*' ? a > 0.05 && b > 0.05 : who[4] == 'A' ? a > 0.05 && b < a / 30.0 : b > 0.05 && a < b / 30.0);
                lines.add(juce::String(who) + ": state " + juce::String(state) + ", " + juce::String(c == nullptr ? 0.0 : c->seconds(), 2) + " s, 440 Hz " + juce::String(a, 4) + ", 1000 Hz " + juce::String(b, 4));
            }
            juce::File::getCurrentWorkingDirectory().getChildFile("sound-test.txt").replaceWithText(lines.joinIntoString("\n"));
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }
        const auto words = getCommandLineParameterArray();
        if (const int at = words.indexOf("--media-test"); at >= 0)  // the build machine: Windows gives the sound of each file, a note of 440 Hz, and it becomes a sound of the soundboard
        {
            juce::StringArray lines;
            bool ok = words.size() > at + 1;
            for (int i = at + 1; i < words.size(); ++i)
            {
                vx::Clip w;
                juce::String error;
                const juce::File f(words[i]);
                const auto start = juce::Time::getMillisecondCounterHiRes();
                const bool read = vx::soundOf(f.getFullPathName().toStdString(), 2.0, w.pcm, w.channels, w.rate);
                w.frames = read ? (int) w.pcm.size() / w.channels : 0;
                const auto took = juce::Time::getMillisecondCounterHiRes() - start;
                double s = 0.0, k = 0.0;
                for (int n = 0; n < w.frames; ++n) { s += w.at(n, 0) * std::sin(2.0 * vx::kPi * 440.0 * n / w.rate); k += w.at(n, 0) * std::cos(2.0 * vx::kPi * 440.0 * n / w.rate); }
                const double note = w.frames == 0 ? 0.0 : 2.0 * std::sqrt(s * s + k * k) / w.frames;
                const auto c = vx::Soundboard::bring(f, error);
                ok = ok && note > 0.05 && w.seconds() > 1.9 && c != nullptr && c->seconds() > 2.8;
                lines.add(f.getFileName() + ": " + juce::String(w.seconds(), 2) + " s, " + juce::String(w.channels) + " x " + juce::String(w.rate, 0) + " Hz, 440 Hz " + juce::String(note, 3) + ", in " + juce::String(took, 0) + " ms; kept "
                          + (c != nullptr ? c->file.getFileName() + " " + juce::String(c->seconds(), 2) + " s" : error));
                if (c != nullptr) c->file.deleteFile();
            }
            juce::File::getCurrentWorkingDirectory().getChildFile("media-test.txt").replaceWithText(lines.joinIntoString("\n"));
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }
        if (const int at = words.indexOf("--apo"); at >= 0)  // started by vx::setUpApo with administrator rights: no window, only the work
        {
            setApplicationReturnValue((int) vx::apoWork(words[at + 1].toStdString(), words[at + 2].toStdString()));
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

        bool keyPressed(const juce::KeyPress& k) override { return getContentComponent()->keyPressed(k); }  // nothing clicked yet: the shortcuts work all the same

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(VisxeurApplication)
