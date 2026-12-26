#pragma once
#if JUCE_WINDOWS
 #include <windows.h>
#else
 #include <sys/resource.h>
#endif

// "--fluid-test": the build machine plays with the window for half a minute, then fluid-test.txt says how regular the pictures were and what they cost
struct FluidTest : private juce::Timer, private juce::ComponentPeer::VBlankListener
{
    FluidTest(MainComponent& m) : main(m)
    {
        auto add = [this](const char* name, double seconds, std::function<void(double)> play) { acts.push_back({ name, seconds, std::move(play), std::strcmp(name, "still") == 0 || std::strcmp(name, "tray") == 0 }); };
        auto every = [](double t, double period, int& last) { const int n = (int) (t / period); return std::exchange(last, n) != n; };
        add("settle", 3.0, [](double) {});
        add("still", 3.0, [](double) {});
        add("profiles", 3.0, [this, every](double t) { if (every(t, 0.4, step)) main.select(ui::raw(vv::presets[(size_t) step % vv::presets.size()].name)); });
        add("slider", 2.5, [this](double t) { brightness().setValue(juce::roundToInt(45.0 * std::sin(t * 5.0)), juce::sendNotificationSync); });
        add("night slider", 2.5, [this](double t) { main.shots->setHour((float) (0.5 - 0.5 * std::cos(t * 4.0))); });
        add("scroll", 2.5, [this](double t) { main.editorView.setViewPosition(0, juce::roundToInt((0.5 - 0.5 * std::cos(t * 4.0)) * juce::jmax(0, main.editor->getHeight() - main.editorView.getHeight()))); });
        add("fold", 3.0, [this, every](double t) { if (every(t, 0.5, step)) main.editor->cards[1]->fold(); });
        add("pages", 5.5, [this, every](double t) { if (!every(t, 0.5, step)) return;
            const double from = ms();
            main.selectTab(step % 11);
            opening << " " << step % 11 << ": " << juce::String(ms() - from, 1); });
        add("back", 0.5, [this](double) { if (main.tab != 0) main.selectTab(0); });
        add("tray", 5.0, [this](double) { if (main.getTopLevelComponent()->isVisible()) main.getTopLevelComponent()->setVisible(false); });
        add("open again", 1.5, [this](double) { if (!main.getTopLevelComponent()->isVisible()) main.showWindow(); });
        startTimer(8);
    }

private:
    struct Act { const char* name; double seconds; std::function<void(double)> play; bool still = false; };

    juce::Slider& brightness() { return main.editor->cards[0]->rows[0]->slider; }

    static double ms() { return juce::Time::getMillisecondCounterHiRes(); }
    static double cpu()  // of the whole app, in ms
    {
       #if JUCE_WINDOWS
        FILETIME a, b, k, u;
        GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u);
        auto v = [](FILETIME f) { return (double) (((juce::uint64) f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000.0; };
        return v(k) + v(u);
       #else
        rusage r {};
        getrusage(RUSAGE_SELF, &r);
        return (double) (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1000.0 + (double) (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1000.0;
       #endif
    }

    void timerCallback() override
    {
        if (now < 0 || ms() - start > acts[(size_t) now].seconds * 1000.0) { if (!next()) return; }
        acts[(size_t) now].play((ms() - start) / 1000.0);
        // The window's own refreshes; in the tray, those of anything left
        const bool tray = std::strcmp(acts[(size_t) now].name, "tray") == 0;
        for (int i = juce::ComponentPeer::getNumPeers(); --i >= 0;)
            if (auto* p = juce::ComponentPeer::getPeer(i); tray || p == main.getPeer()) p->addVBlankListener(this);
        const int pace = acts[(size_t) now].still ? 250 : 8;  // 8 ms: a mouse
        if (getTimerInterval() != pace) startTimer(pace);
    }

    bool next()
    {
        if (now >= 0 && acts[(size_t) now].seconds > 1.0)
        {
            const double seconds = (ms() - start) / 1000.0, used = cpu() - before;
            std::sort(gaps.begin(), gaps.end());
            auto at = [this](double q) { return gaps.empty() ? 0.0 : gaps[(size_t) (q * (double) (gaps.size() - 1))]; };
            report << juce::String(acts[(size_t) now].name).paddedRight(' ', 14)
                   << juce::String((int) gaps.size()).paddedLeft(' ', 6) << " refreshes" << juce::String(at(0.5), 1).paddedLeft(' ', 8) << " ms usual" << juce::String(at(0.95), 1).paddedLeft(' ', 8) << " ms 95 %"
                   << juce::String(at(1.0), 1).paddedLeft(' ', 8) << " ms worst" << (step >= 0 ? " (" + juce::String(slowest) + ")" : juce::String()).paddedRight(' ', 5) << juce::String(used / seconds, 1).paddedLeft(' ', 9) << " ms of processor a second\n";
        }
        if (++now == (int) acts.size())
        {
            stopTimer();
            report << "opening a page, ms:" << opening << "\n";
            juce::File::getCurrentWorkingDirectory().getChildFile("fluid-test.txt").replaceWithText(report);
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
            return false;
        }
        step = -1;
        gaps.clear();
        worst = 0;
        before = cpu();
        start = last = ms();
        return true;
    }

    void onVBlank(double) override
    {
        const double t = ms();
        if (last > 0 && t - last > 0.5)  // two windows on one screen: one refresh
        {
            if (gaps.empty() || t - last > worst) { worst = t - last; slowest = step; }
            gaps.push_back(t - last);
        }
        last = t;
    }

    MainComponent& main;
    std::vector<Act> acts;
    std::vector<double> gaps;
    juce::String report, opening;
    int now = -1, step = -1, slowest = 0;  // slowest: the step of the longest wait
    double start = 0, before = 0, last = 0, worst = 0;
};
