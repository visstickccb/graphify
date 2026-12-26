#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include "BinaryData.h"
#include "Platform.h"
#include <condition_variable>
#include <list>
#include <mutex>
#include <random>
#include <thread>

namespace vx {

// The phone as a remote (assets/remote.html): a small web server for the home network, off until the player turns it on.
// The page itself says nothing; what it shows and does needs the key, which only the QR code gives (after the #, so it is never in an address asked for).
// Nothing goes out on the internet, and only private addresses are answered.
class Remote : private juce::Thread
{
public:
    explicit Remote(juce::PropertiesFile& p) : juce::Thread("Telephone"), props(p) {}
    ~Remote() override { stop(); }

    std::function<void(const juce::var&)> onDo;  // what a phone asks for, on the UI thread

    bool isOn() const { return listener != nullptr; }
    // A phone is looking at it now, or was a moment ago
    bool someone() const { return isOn() && juce::Time::currentTimeMillis() - seen.load() < 13000; }

    // False: every port it knows is taken
    bool start()
    {
        if (isOn()) return true;
        if (key().length() < 20) renew();
        auto s = std::make_unique<juce::StreamingSocket>();
        const int before = props.getIntValue("remotePort", kPort);
        for (int i = -1; i < 10; ++i)
        {
            port = i < 0 ? before : kPort + i;
            if (port < 1024 || port > 65535 || !s->createListener(port)) continue;
            props.setValue("remotePort", port);  // the same one next time: the phone keeps its page
            listener = std::move(s);
            quit = false;
            version = (int) (juce::Time::currentTimeMillis() & 0x3fffffff);
            state = {};
            startThread();
            return true;
        }
        return false;
    }

    void stop()
    {
        if (!isOn()) return;
        signalThreadShouldExit();
        {
            const std::lock_guard<std::mutex> l(lock);
            quit = true;
        }
        changed.notify_all();
        listener->close();
        stopThread(5000);
        for (auto& t : talks) t.thread.join();
        talks.clear();
        listener = nullptr;
        seen = 0;
    }

    // Another key: the phones of before are out
    void renew()
    {
        static constexpr char letters[] = "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz23456789";
        std::random_device chance;
        std::uniform_int_distribution<int> any(0, (int) sizeof letters - 2);
        juce::String k;
        for (int i = 0; i < 22; ++i) k << juce::String::charToString((juce::juce_wchar) letters[any(chance)]);
        {
            const std::lock_guard<std::mutex> l(lock);
            props.setValue("remoteKey", secret = k);
            ++version;
            seen = 0;
        }
        changed.notify_all();
    }

    // What the phones show, as JSON. Told when it changes
    void tell(const juce::String& now)
    {
        {
            const std::lock_guard<std::mutex> l(lock);
            if (now == state) return;
            state = now;
            ++version;
        }
        changed.notify_all();
    }

    // Where a phone finds it, the likeliest first: a PC may have several addresses (Wi-Fi, cable, virtual machines)
    juce::StringArray links() const
    {
        juce::StringArray all;
        for (const auto& a : { juce::String(wayOut()) }) if (atHome(a) && !a.startsWith("127.")) all.add(a);
        for (auto& a : juce::IPAddress::getAllAddresses(false)) if (atHome(a.toString()) && !a.toString().startsWith("127.") && !a.toString().startsWith("169.254.")) all.addIfNotAlreadyThere(a.toString());
        for (auto& a : all) a = "http://" + a + ":" + juce::String(port) + "/#" + secret;
        return all;
    }

    // An address of a home network, or of this very PC
    static bool atHome(const juce::String& a)
    {
        const auto n = juce::StringArray::fromTokens(a, ".", "");
        if (n.size() != 4) return false;
        const int x = n[0].getIntValue(), y = n[1].getIntValue();
        return x == 10 || x == 127 || (x == 192 && y == 168) || (x == 172 && y >= 16 && y < 32) || (x == 169 && y == 254);
    }

private:
    static constexpr int kPort = 47800;
    struct Talk { std::thread thread; std::atomic<bool> over { false }; };

    juce::String key()
    {
        const std::lock_guard<std::mutex> l(lock);
        return secret = props.getValue("remoteKey");
    }

    void run() override
    {
        while (!threadShouldExit())
        {
            std::shared_ptr<juce::StreamingSocket> s(listener->waitForNextConnection());
            talks.remove_if([](Talk& t) { if (!t.over) return false; t.thread.join(); return true; });
            if (s == nullptr) { wait(50); continue; }
            if (talks.size() >= 16 || !atHome(s->getHostName())) continue;
            auto& t = talks.emplace_back();
            t.thread = std::thread([this, s, &t] { talk(*s); t.over = true; });
        }
    }

    // One browser's connection, several requests on it
    void talk(juce::StreamingSocket& s)
    {
        std::string in;
        for (;;)
        {
            const auto end = juce::Time::getMillisecondCounter() + 15000;
            auto more = [&]
            {
                while (!quit && juce::Time::getMillisecondCounter() < end)
                {
                    const int ready = s.waitUntilReady(true, 250);
                    if (ready < 0) return false;
                    if (ready == 0) continue;
                    char some[2048];
                    const int n = s.read(some, sizeof some, false);
                    if (n > 0) in.append(some, (size_t) n);
                    return n > 0;
                }
                return false;
            };
            size_t head;
            while ((head = in.find("\r\n\r\n")) == std::string::npos) if (in.size() > 8000 || !more()) return;
            const auto lines = juce::StringArray::fromLines(juce::String::fromUTF8(in.data(), (int) head));
            auto header = [&](const char* name) -> juce::String
            {
                for (auto& l : lines) if (l.startsWithIgnoreCase(name)) return l.fromFirstOccurrenceOf(":", false, false).trim();
                return {};
            };
            const int size = header("Content-Length:").getIntValue();
            if (size < 0 || size > 4000) return;
            while (in.size() < head + 4 + (size_t) size) if (!more()) return;
            const auto body = juce::String::fromUTF8(in.data() + head + 4, size);
            in.erase(0, head + 4 + (size_t) size);
            const auto what = lines[0].upToLastOccurrenceOf(" ", false, false);
            if (!answer(s, what, header("X-Cle:"), body)) return;
        }
    }

    bool answer(juce::StreamingSocket& s, const juce::String& what, const juce::String& asKey, const juce::String& body)
    {
        if (what == "GET /") return send(s, "200 OK", "text/html; charset=utf-8", BinaryData::remote_html, BinaryData::remote_htmlSize);
        if (what == "GET /logo.png") return send(s, "200 OK", "image/png", BinaryData::logo_png, BinaryData::logo_pngSize);
        const bool looks = what.startsWith("GET /etat?v="), asks = what == "POST /faire";
        if (!looks && !asks) return say(s, "404 Not Found", "{}");
        std::unique_lock<std::mutex> l(lock);
        if (secret.isEmpty() || asKey != secret) { l.unlock(); return say(s, "403 Forbidden", "{}"); }
        seen = juce::Time::currentTimeMillis();
        if (asks)
        {
            l.unlock();
            const auto v = juce::JSON::parse(body);
            if (v.isObject()) juce::MessageManager::callAsync([f = onDo, v] { if (f) f(v); });
            return say(s, "200 OK", "{}");
        }
        // Answered when something has changed since the phone last knew, or after a while
        const int known = what.fromLastOccurrenceOf("=", false, false).getIntValue();
        changed.wait_for(l, std::chrono::seconds(10), [&] { return quit || (state.isNotEmpty() && version != known); });
        if (quit) return false;
        if (asKey != secret) { l.unlock(); return say(s, "403 Forbidden", "{}"); }  // changed meanwhile
        const auto now = "{\"v\":" + juce::String(version) + ",\"e\":" + (state.isEmpty() ? juce::String("null") : state) + "}";
        seen = juce::Time::currentTimeMillis();
        l.unlock();
        return say(s, "200 OK", now);
    }

    bool say(juce::StreamingSocket& s, const char* status, const juce::String& json) { return send(s, status, "application/json; charset=utf-8", json.toRawUTF8(), (int) json.getNumBytesAsUTF8()); }
    bool send(juce::StreamingSocket& s, const char* status, const char* type, const char* data, int size)
    {
        juce::MemoryOutputStream m;
        m << "HTTP/1.1 " << status << "\r\nContent-Type: " << type << "\r\nContent-Length: " << size
          << "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer"
             "\r\nContent-Security-Policy: default-src 'self'; style-src 'unsafe-inline'; script-src 'unsafe-inline'\r\n\r\n";
        m.write(data, (size_t) size);
        // A little at a time: a phone that leaves in the middle does not hold the app when it closes
        const auto* from = static_cast<const char*>(m.getData());
        int left = (int) m.getDataSize();
        for (const auto end = juce::Time::getMillisecondCounter() + 10000; left > 0;)
        {
            if (quit || juce::Time::getMillisecondCounter() > end) return false;
            const int ready = s.waitUntilReady(false, 250);
            if (ready < 0) return false;
            if (ready == 0) continue;
            const int n = s.write(from, juce::jmin(left, 16384));
            if (n <= 0) return false;
            from += n;
            left -= n;
        }
        return true;
    }

    juce::PropertiesFile& props;
    std::unique_ptr<juce::StreamingSocket> listener;
    std::list<Talk> talks;  // of the listening thread, then of stop() once it is over
    std::mutex lock;        // the four below
    std::condition_variable changed;
    juce::String secret, state;
    int version = 0;
    std::atomic<bool> quit { false };
    std::atomic<juce::int64> seen { 0 };
    int port = kPort;
};

}
