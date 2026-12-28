#include "MainComponent.h"
#include "English.h"
#include "BinaryData.h"
#include "Platform.h"
#include "tests/words_test.h"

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
        if (const int at = words.indexOf("--words-test"); at >= 0)  // the build machine: real voices, and the word of one of them recognised (tests/words_test.h)
        {
            juce::MemoryBlock voices;
            juce::File::getCurrentWorkingDirectory().getChildFile(words[at + 1]).loadFileAsData(voices);
            std::string said;
            const bool ok = wordsTest(BinaryData::mots_bin, (size_t) BinaryData::mots_binSize, voices.getData(), voices.getSize(), said);
            juce::File::getCurrentWorkingDirectory().getChildFile("words-test.txt").replaceWithText(said);
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }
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
        if (words.contains("--net-test"))  // again: a site that never answers is dropped at once, an update cut on the way is refused, a whole one is taken
        {
            struct Site : juce::Thread  // answers one request with this many of the 2,000,000 bytes it promised, or never when none
            {
                explicit Site(int n) : Thread("site"), bytes(n) { door.createListener(0, "127.0.0.1"); startThread(); }
                ~Site() override { signalThreadShouldExit(); door.close(); stopThread(5000); }
                void run() override
                {
                    const std::unique_ptr<juce::StreamingSocket> s(door.waitForNextConnection());
                    if (s == nullptr) return;
                    char asked[4096];
                    s->waitUntilReady(true, 5000);  // the question may come after the connection; closing on one that was never read loses the end of the answer
                    s->read(asked, sizeof asked, false);
                    if (bytes == 0) { while (!threadShouldExit()) sleep(10); return; }
                    const juce::String head("HTTP/1.1 200 OK\r\nContent-Length: 2000000\r\nConnection: close\r\n\r\nMZ");
                    s->write(head.toRawUTF8(), head.length());
                    const std::vector<char> rest((size_t) bytes - 2);
                    for (size_t at = 0; at < rest.size() && !threadShouldExit();)  // after read(), a write no longer waits for room: ask first, or the site itself cuts the file
                        if (s->waitUntilReady(false, 100) == 1) at += (size_t) juce::jmax(0, s->write(rest.data() + at, (int) juce::jmin((size_t) 50000, rest.size() - at)));
                    s->waitUntilReady(true, 1000);  // the other side has read it all and closed
                }
                juce::String url() const { return "http://127.0.0.1:" + juce::String(door.getBoundPort()) + "/"; }
                juce::StreamingSocket door;
                const int bytes;
            };
            const auto file = juce::File::createTempFile(".exe");
            vx::Net net;
            const Site cut(1500000), silent(0);
            const bool refused = !net.program(cut.url(), file, "test");
            int taken = 0;
            for (int i = 0; i < 10; ++i) { const Site whole(2000000); taken += net.program(whole.url(), file, "test") ? 1 : 0; }
            juce::WaitableEvent over;
            juce::Thread::launch([&] { net.get(juce::URL(silent.url()), {}, 20000); over.signal(); });
            const bool waits = !over.wait(1000);
            const auto start = juce::Time::getMillisecondCounterHiRes();
            net.stop();
            over.wait(-1);
            const auto took = juce::Time::getMillisecondCounterHiRes() - start;
            file.deleteFile();
            juce::File::getCurrentWorkingDirectory().getChildFile("net-test.txt").replaceWithText(juce::String("cut ") + (refused ? "refused" : "TAKEN") + ", whole taken " + juce::String(taken) + "/10"
                + ", silent " + (waits ? "waits, dropped in " + juce::String(took, 0) + " ms" : juce::String("GAVE UP")));
            setApplicationReturnValue(refused && taken == 10 && waits && took < 500 ? 0 : 1);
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
        if (commandLine.contains("--mic")) dynamic_cast<MainComponent*>(window->getContentComponent())->micIsBack();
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
            // Small laptops: the pages need 1200 x 720, so there everything is drawn a little smaller
            auto& desk = juce::Desktop::getInstance();
            const auto room = desk.getDisplays().getPrimaryDisplay()->userArea.toFloat();
            desk.setGlobalScaleFactor(juce::jmin(1.0f, room.getWidth() / 1200.0f, room.getHeight() / 720.0f));
            const auto screen = desk.getDisplays().getPrimaryDisplay()->userArea;
            setResizeLimits(1200, 720, 4000, 3000);
            centreWithSize(juce::jmin(1300, screen.getWidth()), juce::jmin(820, screen.getHeight()));
            if (content->windowState().isNotEmpty()) restoreWindowStateFromString(content->windowState());
            // Kept from before, or from a bigger screen: the title bar must stay within reach
            if (auto* d = desk.getDisplays().getDisplayForRect(getBounds()))
                if (!d->userArea.contains(getBounds())) setBounds(getBounds().withSize(juce::jmin(getWidth(), d->userArea.getWidth()), juce::jmin(getHeight(), d->userArea.getHeight())).constrainedWithin(d->userArea));
            setVisible(true);
            getContentComponent()->grabKeyboardFocus();
        }

        bool keyPressed(const juce::KeyPress& k) override { return getContentComponent()->keyPressed(k); }  // nothing clicked yet: the shortcuts work all the same

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(VisxeurApplication)
