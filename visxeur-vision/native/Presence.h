#pragma once
#include <juce_events/juce_events.h>
#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace vv {

// « Joue à VX Optic » on the player's Discord profile, only once they said yes. It goes through Discord's own local pipe,
// the one games use for this: nothing passes by our site, nothing is read from Discord. The status goes away with this object.
class Presence : private juce::Thread
{
public:
    explicit Presence(juce::String pipeName = "discord-ipc-") : juce::Thread("Discord"), name(std::move(pipeName)) {}
    ~Presence() override
    {
        signalThreadShouldExit();
        notify();
        pipe.close();  // a reply that never comes
        stopThread(5000);
    }

    void show(const juce::String& details, const juce::String& state, juce::int64 since, const juce::StringPairArray& links)
    {
        auto obj = [](std::initializer_list<juce::NamedValueSet::NamedValue> all) { auto* o = new juce::DynamicObject(); for (auto& v : all) o->setProperty(v.name, v.value); return juce::var(o); };
        juce::Array<juce::var> buttons;
        for (auto& label : links.getAllKeys()) buttons.add(obj({ { "label", label.substring(0, 32) }, { "url", links[label] } }));
        const auto now = obj({ { "name", "VX Optic" }, { "details", details.substring(0, 100) }, { "state", state.substring(0, 100) },
                               { "timestamps", obj({ { "start", since } }) }, { "assets", obj({ { "large_image", kLogo }, { "large_text", "VX Optic" } }) }, { "buttons", buttons } });
        {
            const juce::ScopedLock sl(lock);
            if (juce::JSON::toString(now, true) == juce::JSON::toString(wanted, true)) return;
            wanted = now;
        }
        startThread(Priority::low);
        notify();
    }

private:
    static constexpr const char* kApp = "1578941035738959942";  // the Visxeur bot, as everyone on the server sees it
    static constexpr const char* kLogo = "https://raw.githubusercontent.com/visstickccb/graphify/claude/install-3-skills-ac5f0i/visxeur-discord/images/logo-optic.png";

    void run() override
    {
        while (!threadShouldExit())
        {
            juce::var now;
            {
                const juce::ScopedLock sl(lock);
                now = wanted.clone();
            }
            if (!pipe.isOpen() && !join()) { wait(30000); continue; }  // Discord is not there, or not yet
            if (!tell(now)) { pipe.close(); wait(15000); continue; }   // it closed
            const auto sent = juce::Time::getMillisecondCounter();
            wait(60000);  // said again every minute: Discord may have restarted
            while (!threadShouldExit() && juce::Time::getMillisecondCounter() - sent < 5000) wait(1000);  // it takes 5 changes every 20 s
        }
    }

    bool join()
    {
        for (int i = 0; i < 10 && !threadShouldExit(); ++i)
        {
            const auto one = name + juce::String(i);
           #if JUCE_WINDOWS
            if (!WaitNamedPipeW(("\\\\.\\pipe\\" + one).toWideCharPointer(), 50)) continue;  // openExisting would look for it for 200 ms
           #else
            if (!juce::File("/tmp/" + one + "_in").exists()) continue;
           #endif
            auto* hello = new juce::DynamicObject();
            hello->setProperty("v", 1);
            hello->setProperty("client_id", kApp);
            juce::var ready;
            if (pipe.openExisting(one) && !threadShouldExit() && write(0, juce::var(hello)) && read(ready) && ready["evt"].toString() == "READY") return true;
            pipe.close();
        }
        return false;
    }

    // False: nobody at the other end
    bool tell(const juce::var& activity)
    {
        for (;;)
        {
            if (nameless) activity.getDynamicObject()->removeProperty("name");
            auto* args = new juce::DynamicObject();
           #if JUCE_WINDOWS
            args->setProperty("pid", (int) GetCurrentProcessId());
           #else
            args->setProperty("pid", 1);
           #endif
            args->setProperty("activity", activity);
            auto* o = new juce::DynamicObject();
            const auto nonce = juce::String(++count);
            o->setProperty("cmd", "SET_ACTIVITY");
            o->setProperty("args", juce::var(args));
            o->setProperty("nonce", nonce);
            juce::var answer;
            if (!write(1, juce::var(o))) return false;
            do { if (!read(answer)) return false; } while (answer["nonce"].toString() != nonce);
            if (answer["evt"].toString() != "ERROR" || std::exchange(nameless, true)) return true;  // a refusal: once more, without the name
        }
    }

    // A frame: what it is and how long, on 4 bytes each, then the text. Written in one go
    bool write(int op, const juce::var& what) { return write(op, juce::JSON::toString(what, true).toStdString()); }
    bool write(int op, const std::string& text)
    {
        juce::MemoryOutputStream m;
        m.writeInt(op);
        m.writeInt((int) text.size());
        m.write(text.data(), text.size());
        return pipe.write(m.getData(), (int) m.getDataSize(), 2000) == (int) m.getDataSize();
    }
    bool take(char* to, int size)
    {
        while (size > 0)
        {
            const int n = pipe.read(to, size, 2000);
            if (n <= 0) return false;
            to += n;
            size -= n;
        }
        return true;
    }
    bool read(juce::var& what)
    {
        for (;;)
        {
            char head[8];
            if (!take(head, 8)) return false;
            const int op = (int) juce::ByteOrder::littleEndianInt(head), size = (int) juce::ByteOrder::littleEndianInt(head + 4);
            if (size < 0 || size > 1 << 20) return false;
            std::string text((size_t) size, 0);
            if (!take(text.data(), size)) return false;
            if (op == 3) { if (!write(4, text)) return false; continue; }  // "still there?"
            if (op != 1) return false;                                       // it says goodbye
            what = juce::JSON::parse(juce::String::fromUTF8(text.data(), size));
            return true;
        }
    }

    const juce::String name;
    juce::NamedPipe pipe;
    juce::CriticalSection lock;
    juce::var wanted;
    bool nameless = false;  // an older Discord refuses it
    int count = 0;
};

}
