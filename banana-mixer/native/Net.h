#pragma once
#include <juce_core/juce_core.h>

namespace vx
{

// The app's internet requests. stop() makes them all fail at once: closing the app, or changing its language or theme, never waits for a slow network
class Net
{
public:
    // As juce::URL::createInputStream: none when it fails
    std::unique_ptr<juce::InputStream> get(const juce::URL& url, const juce::String& headers, int timeoutMs, int* status = nullptr, bool post = false)
    {
        auto s = std::make_unique<Stream>(*this, url, post);
        if (headers.isNotEmpty()) s->withExtraHeaders(headers);
        const bool ok = s->withConnectionTimeout(timeoutMs).connect(nullptr) && !s->isError();
        if (status != nullptr) *status = s->getStatusCode();
        if (!ok) return nullptr;
        return s;
    }

    // An update: true only when it came whole. A cut one put in place of the app would never start again
    bool program(const juce::String& url, const juce::File& to, const juce::String& agent)
    {
        to.deleteFile();
        int st = 0;
        {
            const auto in = get(juce::URL(url), "User-Agent: " + agent, 15000, &st);
            const auto out = to.createOutputStream();
            if (in == nullptr || st != 200 || out == nullptr) return false;
            const auto whole = in->getTotalLength(), got = out->writeFromInputStream(*in, -1);
            out->flush();
            if (got < 1000000 || (whole > 0 && got != whole) || out->getStatus().failed()) return false;
        }
        juce::FileInputStream f(to);
        return f.openedOk() && f.readByte() == 'M' && f.readByte() == 'Z';  // a real Windows exe
    }

    void stop()
    {
        const juce::ScopedLock l(lock);
        stopped = true;
        for (auto* s : open) s->cancel();
    }

private:
    struct Stream : juce::WebInputStream
    {
        Stream(Net& n, const juce::URL& u, bool post) : WebInputStream(u, post), net(n)
        {
            const juce::ScopedLock l(net.lock);
            net.open.add(this);
            if (net.stopped) cancel();
        }
        ~Stream() override { const juce::ScopedLock l(net.lock); net.open.removeFirstMatchingValue(this); }
        Net& net;
    };
    juce::CriticalSection lock;
    juce::Array<Stream*> open;
    bool stopped = false;
};

} // namespace vx
