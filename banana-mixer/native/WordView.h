#pragma once
#include "BinaryData.h"
#include "Icons.h"
#include "Words.h"

namespace vx
{
// Listens to the microphone for the player's own words (Words.h). Nothing runs while there is none, and no sound is ever kept.
// Both apps have one: Visxeur Audio gives it the sound its mixer already has (push), VX Optic lets it read the microphone (source)
class WordEar : private juce::Thread
{
public:
    struct Word { juce::String to; words::Print print; };  // to: "son/<file name>", "voix/<id>" or "clip"
    using Clean = std::function<float(float)>;             // a noise remover, made anew for each sample rate
    using Source = std::function<void(std::vector<float>&)>;  // what came since the last call, at 48 kHz; made, used and let go on this thread

    WordEar(juce::PropertiesFile& p, std::function<Clean(double)> cleaner, std::function<Source()> source = {})
        : juce::Thread("Words"), props(p), makeClean(std::move(cleaner)), makeSource(std::move(source))
    {
        good = net.load(BinaryData::mots_bin, (size_t) BinaryData::mots_binSize);
        jassert(good);
        const auto& all = props.getAllProperties();
        for (auto& k : all.getAllKeys())
        {
            Word w { k.fromFirstOccurrenceOf("mot/", false, false), {} };
            if (k.startsWith("mot/") && read(all[k], w.print)) known.push_back(w);
        }
        wake();
    }
    ~WordEar() override { on = false; stopThread(3000); }

    std::function<void(const juce::String&)> onWord;        // UI thread: this one was said
    std::function<void(const words::Print&, int)> onSaid;   // UI thread, while learning: anything said, and which word it is (-1: none)

    // UI thread
    bool has(const juce::String& to) const { return find(to) >= 0; }
    int count() const { return (int) known.size(); }
    juce::String nameOf(int i) const { return known[(size_t) i].to; }
    void set(const juce::String& to, const words::Print& p)
    {
        drop(to);
        known.push_back({ to, p });
        juce::MemoryBlock b(p.size());
        for (size_t i = 0; i < p.size(); ++i) b[i] = (char) juce::roundToInt(juce::jlimit(-1.0f, 1.0f, p[i]) * 127.0f);
        props.setValue("mot/" + to, b.toBase64Encoding());
        props.saveIfNeeded();
        wake();
    }
    void drop(const juce::String& to)
    {
        props.removeValue("mot/" + to);
        if (const int i = find(to); i >= 0) known.erase(known.begin() + i);
        wake();
    }
    void move(const juce::String& from, const juce::String& to)
    {
        if (const int i = find(from); i >= 0 && from != to) { const auto p = known[(size_t) i].print; drop(from); set(to, p); }
    }
    void look(bool yes) { looked = yes; learning = learning && yes; wake(); }  // the page is there: it wants to hear everything
    void learn(bool yes) { learning = yes; }
    void rest(bool yes) { resting = yes; wake(); }  // no use for the words right now: the microphone is let go
    // Which word it is, -1: none
    int which(const words::Print& p, float limit = words::kFire) const
    {
        int best = -1;
        for (size_t i = 0; i < known.size(); ++i) if (const float s = words::alike(p, known[i].print); s > limit) { limit = s; best = (int) i; }
        return best;
    }

    void prepare(double fs) { rate = fs; }
    void push(const float* const* in, const bool* open, int n)  // audio thread
    {
        if (!on.load(std::memory_order_relaxed)) return;
        const auto w = fifo.write(n);
        int i = 0;
        w.forEach([&](int at) { ring[(size_t) at] = (open[0] ? in[0][i] : 0.0f) + (open[1] ? in[1][i] : 0.0f); ++i; });
    }
    std::atomic<float> level { 0.0f };  // the loudest since the page looked

private:
    int find(const juce::String& to) const { for (size_t i = 0; i < known.size(); ++i) if (known[i].to == to) return (int) i; return -1; }
    static bool read(const juce::String& s, words::Print& p)
    {
        juce::MemoryBlock b;
        if (!b.fromBase64Encoding(s) || b.getSize() != p.size()) return false;
        float len = 0.0f;
        for (size_t i = 0; i < p.size(); ++i) { p[i] = (float) (int8_t) b[i]; len += p[i] * p[i]; }
        for (auto& v : p) v /= std::sqrt(juce::jmax(1.0f, len));
        return len > 1.0f;
    }
    void wake()
    {
        const bool want = good && (looked || (!known.empty() && !resting));
        if (want && !isThreadRunning()) { fifo.reset(); startThread(juce::Thread::Priority::low); }
        on = want;
        if (!want) stopThread(3000);
    }

    void run() override
    {
        Clean clean;
        const auto source = makeSource ? makeSource() : Source();
        words::Down down;
        words::Cutter cut;
        words::Doze doze;
        cut.said = [this](const words::Picture& p)
        {
            const auto print = net.of(p);
            juce::MessageManager::callAsync([this, print, here = std::weak_ptr<bool>(alive)] { if (!here.expired()) said(print); });
        };
        std::vector<float> x;
        double fs = 0.0;
        while (!threadShouldExit())
        {
            wait(25);
            if (const double now = rate; now != fs) { fs = now; if (makeClean) clean = makeClean(fs); down.prepare(fs); cut.clear(); }
            x.clear();
            if (source) source(x);
            else fifo.read(fifo.getNumReady()).forEach([&](int at) { x.push_back(ring[(size_t) at]); });
            float top = level;
            for (float v : x) top = juce::jmax(top, std::abs(v));
            level = top;
            doze.push(x, [&](float v) { down.push(clean ? clean(v) : v, [&](float y) { cut.push(&y, 1); }); });
        }
    }
    void said(const words::Print& p)
    {
        const int w = which(p);
        if (onSaid) onSaid(p, w);
        if (w >= 0 && !learning && onWord) onWord(known[(size_t) w].to);
    }

    juce::PropertiesFile& props;
    words::Net net;
    bool good = false;
    std::vector<Word> known;
    std::atomic<bool> on { false }, learning { false };
    const std::function<Clean(double)> makeClean;
    const std::function<Source()> makeSource;
    bool looked = false, resting = makeSource != nullptr;  // a microphone of its own is only opened once the app says so
    std::atomic<double> rate { 48000.0 };
    juce::AbstractFifo fifo { 1 << 16 };
    std::vector<float> ring = std::vector<float>(1 << 16);
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);
};
} // namespace vx

namespace ui
{
// "Mot magique": over the page, a word said three times, and from then on it plays this sound, puts this voice on or keeps the clip
struct WordView : juce::Component, private juce::Timer
{
    WordView(vx::WordEar& e, std::function<void(bool)> blipper, const juce::String& target, const juce::String& targetName) : ear(e), blip(std::move(blipper)), to(target), name(targetName)
    {
        for (auto* p : { &back, &other, &drop }) { momentary(*p); addAndMakeVisible(p); }
        momentary(allow);
        allow.setToggleState(true, juce::dontSendNotification);
        allow.onClick = [] { juce::URL("ms-settings:privacy-microphone").launchInDefaultBrowser(); };
        addChildComponent(allow);
        back.onClick = [this] { if (onClose) onClose(); };
        other.onClick = [this] { takes.clear(); note = {}; learn(true); };
        drop.onClick = [this] { ear.drop(to); if (onClose) onClose(); };
        styleLabel(title, 20.0f, text, true);
        title.setText(tx("Mot magique"), juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(clip ? tx("Dis un mot, et le clip est sauvé. Ni touche, ni internet : tout reste sur ton PC.") : tx("Dis un mot, et ça part. Ni touche, ni internet : tout reste sur ton PC."), juce::dontSendNotification);
        addAndMakeVisible(title);
        addAndMakeVisible(sub);
        ear.onSaid = [this](const vx::words::Print& p, int which) { learning ? take(p, which) : tried(which); };
        learn(!ear.has(to));
        ear.look(true);
        startTimerHz(30);
    }
    ~WordView() override { ear.onSaid = nullptr; ear.look(false); }
    // Windows keeps the microphone from the app: said at once, with the button to its settings, until something is heard
    void micIsRefused() { refused = true; heardAt -= 5000; }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(bg);
        const auto r = stage.toFloat();
        paintCard(g, r);
        const juce::Point<float> c(r.getCentreX(), r.getY() + r.getHeight() * 0.36f);
        const float R = juce::jmin(96.0f, r.getHeight() * 0.23f);
        const auto disc = juce::Rectangle<float>(2.0f * R, 2.0f * R).withCentre(c);
        const auto tint = flash > 0.0f ? juce::Colour(0xff5ee6a8) : cyan;
        g.setColour(tint.withAlpha(0.08f + 0.2f * flash));
        g.fillEllipse(disc.expanded(14.0f + 56.0f * juce::jmax(shown, flash)));
        g.setColour(tint.withAlpha(0.16f + 0.2f * flash));
        g.fillEllipse(disc.expanded(4.0f + 24.0f * juce::jmax(shown, flash)));
        g.setColour(cardTop);
        g.fillEllipse(disc);
        drawIcon(g, flash > 0.0f || !learning ? "check" : "mic", disc.withSizeKeepingCentre(R * 0.8f, R * 0.8f), tint, 1.7f);
        for (int i = 0; i < 3 && learning; ++i)  // one arc for each time it was said
        {
            juce::Path arc;
            const float a = (float) i * juce::MathConstants<float>::twoPi / 3.0f;
            arc.addCentredArc(c.x, c.y, R - 5.0f, R - 5.0f, 0.0f, a + 0.09f, a + juce::MathConstants<float>::twoPi / 3.0f - 0.09f, true);
            g.setColour(i < (int) takes.size() ? tint : juce::Colours::white.withAlpha(0.10f));
            g.strokePath(arc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        auto words = r.withTop(c.y + R + 34.0f).reduced(24.0f, 0.0f);
        g.setColour(text);
        g.setFont(font(25.0f, true));
        const auto quoted = tx("« ") + name + tx(" »");
        g.drawText(!learning ? (clip ? tx("Dis ton mot, et le clip est sauvé") : tx("Dis ton mot : ") + quoted + (to.startsWith("voix/") ? tx(" se met") : tx(" part"))) : takes.empty() ? (clip ? tx("Dis le mot de ton choix") : tx("Dis ton mot pour ") + quoted) : takes.size() == 1 ? tx("Encore deux fois, pareil") : tx("Une dernière fois"),
                   words.removeFromTop(34.0f), juce::Justification::centred, true);
        const bool bad = silent || trouble;
        g.setColour(bad ? hot : muted);
        g.setFont(font(15.0f));
        g.drawFittedText(silent && refused ? tx("Windows bloque ton micro : allume « Autoriser les applications de bureau à accéder à votre microphone », en bas de la page des réglages.")
                         : silent ? (clip ? tx("Je n'ai rien entendu : ton micro est coupé, ou ce n'est pas celui choisi dans Windows.") : tx("Je n'ai rien entendu : ton micro est coupé ou éteint. Regarde l'onglet Sortie."))
                         : note.isNotEmpty() ? note
                         : learning ? tx("Le mieux : deux syllabes ou plus, et pas un mot que tu dis tout le temps. Exemples : « abracadabra », « surprise ».")
                         : clip     ? tx("Dis-le seul, avec un petit silence avant et après, pendant que les clips enregistrent.")
                                    : tx("Dis-le seul, avec un petit silence avant et après. Le redire l'arrête."),
                         words.removeFromTop(44.0f).toNearestInt(), juce::Justification::centredTop, 2, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(48);
        back.setBounds(top.removeFromLeft(110).withSizeKeepingCentre(110, 40));
        top.removeFromLeft(14);
        title.setBounds(top.removeFromTop(26));
        sub.setBounds(top);
        r.removeFromTop(12);
        stage = r;
        auto foot = r.removeFromBottom(66).withTrimmedBottom(20).withSizeKeepingCentre(346, 46);
        allow.setBounds(foot.withSizeKeepingCentre(230, 46));
        other.setBounds(foot.removeFromLeft(170));
        drop.setBounds(foot.removeFromRight(170));
    }

    std::function<void()> onClose;

private:
    void learn(bool yes)
    {
        learning = yes;
        ear.learn(yes);
        other.setVisible(!yes);
        drop.setVisible(!yes);
        repaint();
    }
    void tell(const juce::String& t, bool bad) { note = t; trouble = bad; if (blip) blip(!bad); repaint(); }

    // One more take. It has to be the same word as before, and not the word of something else
    void take(const vx::words::Print& p, int which)
    {
        if (which >= 0 && ear.nameOf(which) != to) return tell(tx("Ce mot sert déjà à autre chose : choisis-en un autre."), true);
        for (auto& t : takes)
            if (vx::words::alike(p, t) < vx::words::kSame)
            {
                if (++missed > 1) { missed = 0; takes = { p }; return tell(tx("On repart de ce mot-là. Redis-le pareil."), true); }  // the first one was the odd one
                return tell(tx("Pas tout à fait pareil. Redis-le, à la même vitesse."), true);
            }
        missed = 0;
        takes.push_back(p);
        flash = 1.0f;
        if (takes.size() < 3) return tell({}, false);
        vx::words::Print sum {};
        float len = 0.0f;
        for (size_t i = 0; i < sum.size(); ++i) { for (auto& t : takes) sum[i] += t[i]; len += sum[i] * sum[i]; }
        for (auto& v : sum) v /= std::sqrt(len);
        ear.set(to, sum);
        takes.clear();
        learn(false);
        tell({}, false);
    }
    void tried(int which)
    {
        if (which >= 0 && ear.nameOf(which) == to) { flash = 1.0f; trouble = false; note = tx("Reconnu ! Ça marche partout, même en jeu."); }
        else { trouble = true; note = tx("Pas reconnu. Dis-le seul, comme tout à l'heure."); }
        repaint();
    }

    void timerCallback() override
    {
        if (!isShowing()) { if (onClose) onClose(); return; }  // minimised: nobody is there to teach a word, the microphone is let go
        const float in = ear.level.exchange(0.0f);
        heardAt = in > 0.0005f ? juce::Time::getMillisecondCounter() : heardAt;
        const bool quiet = juce::Time::getMillisecondCounter() - heardAt > 4000;
        const float was = shown + flash;
        shown += (juce::jmin(1.0f, std::sqrt(in) * 1.3f) - shown) * 0.4f;
        if (shown < 0.01f) shown = 0.0f;
        flash = juce::jmax(0.0f, flash - 0.035f);
        if (in > 0.0005f) refused = false;
        if (const bool ask = refused && quiet; ask != allow.isVisible()) { allow.setVisible(ask); other.setVisible(!learning && !ask); drop.setVisible(!learning && !ask); }
        if (std::exchange(silent, quiet) != quiet || std::abs(shown + flash - was) > 0.002f) repaint(stage);
    }

    vx::WordEar& ear;
    const std::function<void(bool)> blip;
    const juce::String to, name;
    const bool clip = to == "clip";
    std::vector<vx::words::Print> takes;
    bool learning = true, silent = false, trouble = false, refused = false;
    int missed = 0;
    float shown = 0.0f, flash = 0.0f;
    juce::uint32 heardAt = juce::Time::getMillisecondCounter();
    juce::String note;
    juce::Rectangle<int> stage;
    juce::Label title, sub;
    Pill back { tx("Retour") }, other { tx("Changer de mot"), Pill::Look::chan }, drop { tx("Retirer le mot"), Pill::Look::chan }, allow { tx("Autoriser le micro"), Pill::Look::grad };
};
} // namespace ui
