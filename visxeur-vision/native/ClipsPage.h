#pragma once
#include "Clips.h"
#include "Screens.h"

namespace ui
{
// A question and its possible answers, one picked
struct Choice : juce::Component
{
    Choice(const juce::String& title, const juce::StringArray& answers, std::function<void(int)> pick)
    {
        styleLabel(label, 13.5f, text, true);
        label.setText(title, juce::dontSendNotification);
        addAndMakeVisible(label);
        for (int i = 0; i < answers.size(); ++i)
        {
            pills.push_back(std::make_unique<Pill>(answers[i], Pill::Look::chan));
            momentary(*pills.back());
            pills.back()->onClick = [pick, i] { pick(i); };
            addAndMakeVisible(*pills.back());
        }
    }
    void set(int i) { for (size_t k = 0; k < pills.size(); ++k) pills[k]->setToggleState((int) k == i, juce::dontSendNotification); }
    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds(r.removeFromLeft(74));
        const int w = r.getWidth() / juce::jmax(1, (int) pills.size());
        for (auto& p : pills) p->setBounds(r.removeFromLeft(w).reduced(2, 0));
    }
    juce::Label label;
    std::vector<std::unique_ptr<Pill>> pills;
};

struct ClipTile : juce::Component
{
    explicit ClipTile(const juce::File& f) : file(f) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.09f : 0.04f));
        g.fillRoundedRectangle(r, 12.0f);
        auto pic = r.removeFromTop(r.getHeight() - 46.0f).reduced(6.0f);
        juce::Path clip;
        clip.addRoundedRectangle(pic, 8.0f);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(clip);
            g.setColour(juce::Colours::black.withAlpha(0.4f));
            g.fillRect(pic);
            if (thumb.isValid()) g.drawImage(thumb, pic, juce::RectanglePlacement::fillDestination);
        }
        if (over || !thumb.isValid())
        {
            const auto c = pic.getCentre();
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillEllipse(c.x - 20.0f, c.y - 20.0f, 40.0f, 40.0f);
            juce::Path p;
            p.addTriangle(c.x - 6.0f, c.y - 9.0f, c.x - 6.0f, c.y + 9.0f, c.x + 10.0f, c.y);
            g.setColour(juce::Colours::white);
            g.fillPath(p);
        }
        const auto t = r.reduced(10.0f, 5.0f);
        g.setColour(ui::text);
        g.setFont(font(13.0f, true));
        g.drawText(file.getFileNameWithoutExtension(), t, juce::Justification::topLeft, true);
        g.setColour(muted);
        g.setFont(font(11.5f));
        g.drawText(juce::File::descriptionOfSizeInBytes(file.getSize()) + tx("  ·  clic droit : partager, renommer"), t, juce::Justification::bottomLeft, true);
    }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
    void mouseUp(const juce::MouseEvent& e) override { if (getLocalBounds().contains(e.getPosition())) onPick(e.mods.isPopupMenu()); }
    const juce::File file;
    juce::Image thumb;
    bool over = false;
    std::function<void(bool)> onPick;
};

// "Clips" tab: the recorder and its settings on the left, the saved clips on the right
struct ClipsPage : juce::Component
{
    explicit ClipsPage(juce::PropertiesFile& p) : props(p)
    {
        s.seconds = juce::jlimit(15, 120, props.getIntValue("clipSeconds", 30));
        s.height = props.getIntValue("clipHeight", 1080) > 720 ? 1080 : 720;
        s.fps = props.getIntValue("clipFps", 60) > 30 ? 60 : 30;
        s.mic = props.getBoolValue("clipMic", false);
        device = props.getValue("clipScreen");
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Clips", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        hint({});
        styleLabel(state, 13.0f, muted, false, juce::Justification::topLeft);
        state.setMinimumHorizontalScale(1.0f);
        styleLabel(none, 14.0f, muted, false, juce::Justification::centred);
        none.setText(tx("Tes clips apparaîtront ici."), juce::dontSendNotification);
        on.setToggleState(props.getBoolValue("clipOn", false), juce::dontSendNotification);
        on.onClick = [this] { changed(); };
        gameOnly.detail = tx("Rien n'est capturé sur le bureau");
        gameOnly.setToggleState(props.getBoolValue("clipGameOnly", true), juce::dontSendNotification);
        gameOnly.onClick = [this] { changed(); };
        mic.detail = tx("Ajoute ta voix au son du jeu");
        mic.setToggleState(s.mic, juce::dontSendNotification);
        mic.onClick = [this] { s.mic = mic.getToggleState(); changed(); };
        momentary(save);
        save.onClick = [this] { if (onSave) onSave(); };
        momentary(folder);
        folder.onClick = [] { dir().createDirectory(); dir().revealToUser(); };
        screens.lit = [this](const juce::String& d) { return d == device; };
        screens.onPick = [this](const juce::String& d) { device = d; changed(); };
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &on, &state, &length, &quality, &rate, &gameOnly, &mic, &screens, &save, &folder, &view, &none })
            addAndMakeVisible(c);
        show();
    }
    ~ClipsPage() override { pool.removeAllJobs(true, 5000); }

    static juce::File dir() { return juce::File::getSpecialLocation(juce::File::userMoviesDirectory).getChildFile("VX Optic"); }
    static juce::File newFile() { return dir().getNonexistentChildFile("Clip " + juce::Time::getCurrentTime().formatted("%Y-%m-%d %Hh%Mm%S"), ".mp4"); }

    void changed()
    {
        props.setValue("clipOn", on.getToggleState());
        props.setValue("clipGameOnly", gameOnly.getToggleState());
        props.setValue("clipSeconds", s.seconds);
        props.setValue("clipHeight", s.height);
        props.setValue("clipFps", s.fps);
        props.setValue("clipMic", s.mic);
        props.setValue("clipScreen", device);
        show();
        if (onChange) onChange();
    }

    void show()
    {
        length.set(juce::Array<int> { 15, 30, 60, 120 }.indexOf(s.seconds));
        quality.set(s.height > 720 ? 1 : 0);
        rate.set(s.fps > 30 ? 1 : 0);
        screens.repaint();
    }

    // The screen to record: the chosen one, else the main one
    juce::String screen()
    {
        const auto list = vv::monitors();
        if (std::none_of(list.begin(), list.end(), [this](auto& m) { return m.device == device; }))
        {
            device = {};
            for (auto& m : list) if (m.primary || device.isEmpty()) device = m.device;
        }
        return device;
    }

    void say(const juce::String& t, bool bad)
    {
        state.setColour(juce::Label::textColourId, bad ? hot : muted);
        state.setText(t, juce::dontSendNotification);
    }

    void hint(const juce::String& t) { sub.setText(t.isNotEmpty() ? t : tx("Garde les dernières secondes de ta partie. Une touche, et le clip est enregistré."), juce::dontSendNotification); }
    juce::Image thumbOf(const juce::File& f) { return thumbs[f.getFullPathName()]; }

    void refresh()
    {
        screen();
        screens.show(sortedMonitors());
        auto files = dir().findChildFiles(juce::File::findFiles, false, "*.mp4");
        std::sort(files.begin(), files.end(), [](auto& a, auto& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
        files.resize(juce::jmin(files.size(), 60));  // shortcut: the 60 newest; the folder button shows the rest
        tiles.clear();
        for (auto& f : files)
        {
            auto t = std::make_unique<ClipTile>(f);
            t->onPick = [this, f](bool menu) { if (menu) options(f); else f.startAsProcess(); };
            if (const auto it = thumbs.find(f.getFullPathName()); it != thumbs.end()) t->thumb = it->second;
            else
            {
                thumbs[f.getFullPathName()] = {};
                juce::Component::SafePointer<ClipsPage> self(this);
                pool.addJob([self, f]
                {
                    const auto img = vv::videoThumbnail(f);
                    juce::MessageManager::callAsync([self, f, img]
                    {
                        if (self == nullptr) return;
                        self->thumbs[f.getFullPathName()] = img;
                        for (auto& tile : self->tiles) if (tile->file == f) { tile->thumb = img; tile->repaint(); }
                    });
                });
            }
            grid.addAndMakeVisible(*t);
            tiles.push_back(std::move(t));
        }
        none.setVisible(tiles.empty());
        resized();
    }

    void options(const juce::File& f)
    {
        juce::PopupMenu m;
        m.addItem(1, "Lire");
        m.addItem(5, "Partager sur le forum");
        m.addItem(2, "Voir dans le dossier");
        m.addItem(3, "Renommer");
        m.addItem(4, tx("Mettre à la corbeille"));
        juce::Component::SafePointer<ClipsPage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options(), [self, f](int r)
        {
            if (self == nullptr) return;
            if (r == 1) f.startAsProcess();
            if (r == 2) f.revealToUser();
            if (r == 5 && self->onShare) self->onShare(f);
            if (r == 3 && self->onRename) self->onRename(f);
            if (r == 4) { f.moveToTrash(); self->refresh(); }
        });
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    void resized() override
    {
        auto r = getLocalBounds();
        heading.setBounds(r.removeFromTop(36));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(18);
        left = r.removeFromLeft(juce::jmin(380, r.getWidth() * 4 / 9));
        r.removeFromLeft(16);
        right = r;
        auto l = left.reduced(20, 14);
        on.setBounds(l.removeFromTop(34));
        state.setBounds(l.removeFromTop(52));
        save.setBounds(l.removeFromBottom(46).expanded(3, 0));
        l.removeFromBottom(8);
        for (auto* c : { &length, &quality, &rate }) { c->setBounds(l.removeFromTop(36)); l.removeFromTop(6); }
        l.removeFromTop(6);
        gameOnly.setBounds(l.removeFromTop(36));
        l.removeFromTop(12);
        mic.setBounds(l.removeFromTop(36));
        l.removeFromTop(12);
        screens.setBounds(l.withHeight(juce::jmin(150, l.getHeight())));
        screens.setVisible(screens.getHeight() > 50);
        auto q = right.reduced(18, 14);
        folder.setBounds(q.removeFromTop(40).removeFromRight(160));
        q.removeFromTop(10);
        view.setBounds(q);
        none.setBounds(q);
        const int cols = juce::jmax(1, q.getWidth() / 230), w = (q.getWidth() - 10 - (cols - 1) * 10) / cols, h = w * 9 / 16 + 46;
        for (int i = 0; i < (int) tiles.size(); ++i) tiles[(size_t) i]->setBounds((i % cols) * (w + 10), (i / cols) * (h + 10), w, h);
        grid.setSize(q.getWidth() - 10, ((int) tiles.size() + cols - 1) / cols * (h + 10));
    }

    vv::ClipSettings s;
    juce::String device;
    Switch on { "Enregistrement des clips" }, gameOnly { tx("Seulement en plein écran") }, mic { "Micro" };
    Pill save { "Sauver le clip", Pill::Look::grad };
    std::function<void()> onChange, onSave;
    std::function<void(const juce::File&)> onRename, onShare;

private:
    juce::PropertiesFile& props;
    juce::Label heading, sub, state, none;
    Choice length { tx("Durée"), { "15 s", "30 s", "1 min", "2 min" }, [this](int i) { s.seconds = juce::Array<int> { 15, 30, 60, 120 }[i]; changed(); } };
    Choice quality { tx("Qualité"), { "720p", "1080p" }, [this](int i) { s.height = i ? 1080 : 720; changed(); } };
    Choice rate { "Images", { "30 FPS", "60 FPS" }, [this](int i) { s.fps = i ? 60 : 30; changed(); } };
    ScreenMap screens;
    Pill folder { "Ouvrir le dossier" };
    juce::Viewport view;
    juce::Component grid;
    std::vector<std::unique_ptr<ClipTile>> tiles;
    std::map<juce::String, juce::Image> thumbs;
    juce::Rectangle<int> left, right;
    juce::ThreadPool pool { 1 };
};
}
