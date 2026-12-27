#pragma once
#include "BestOfView.h"
#include "Wheel.h"
#include "WordView.h"
#include "MicRight.h"

namespace ui
{
// Laid over the middle of a before / after video: what each half shows, and the app's eye that opens as the filter comes in (k: 0..1)
inline juce::Image reelMark(float k)
{
    juce::Image img(juce::Image::ARGB, 1080, 300, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    const auto m = img.getBounds().toFloat().getCentre();
    g.setColour(juce::Colours::white);
    g.fillRect(0.0f, m.y - 2.0f, 1080.0f, 4.0f);
    const auto disc = juce::Rectangle<float>(132.0f, 132.0f).withCentre(m);
    g.fillEllipse(disc.expanded(4.0f));
    g.setColour(dark);
    g.fillEllipse(disc);
    drawEye(g, disc.reduced(27.0f), juce::jmap(k, -0.4f, 0.7f), muted.interpolatedWith(cyan, k));
    auto pill = [&](const juce::String& t, float y, float w, juce::Colour back, juce::Colour ink, float alpha)
    {
        const auto r = juce::Rectangle<float>(w, 54.0f).withCentre({ m.x, y });
        g.setColour(back.withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(r, 27.0f);
        g.setColour(ink.withMultipliedAlpha(alpha));
        g.setFont(font(26.0f, true));
        g.drawText(t, r, juce::Justification::centred, false);
    };
    pill(tx("SANS"), m.y - 108.0f, 130.0f, dark.withAlpha(0.82f), text, 1.0f);
    pill(tx("AVEC VX OPTIC"), m.y + 108.0f, 272.0f, cyan, dark, k);
    return img;
}

struct ClipTile : juce::Component
{
    explicit ClipTile(const juce::File& f) : file(f), made(f.getFileName().contains(kReel) || f.getFileName().contains(kFiltered) || f.getFileName().contains(kEdited) || f.getFileName().startsWith(kBest)) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    static constexpr const char *kReel = " - TikTok", *kFiltered = " - avec filtre", *kEdited = " - montage", *kBest = "Best-of ";  // ends (and the beginning) of the names of the videos made from a clip
    // Over the picture, at the bottom: 0 Modifier, 1 Avant / après
    juce::Rectangle<float> button(int i) const
    {
        const float w = juce::jmin(110.0f, ((float) getWidth() - 34.0f) * 0.5f);
        return { (float) getWidth() - 14.0f - (float) (2 - i) * w - (float) (1 - i) * 6.0f, (float) getHeight() - 46.0f - 42.0f, w, 28.0f };
    }
    int buttonAt(juce::Point<float> p) const { return made || done >= 0.0f ? -1 : button(0).contains(p) ? 0 : button(1).contains(p) ? 1 : -1; }
    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.09f : 0.04f));
        g.fillRoundedRectangle(r, corner(12.0f));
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
        if (done >= 0.0f)  // its video is being made
        {
            const auto bar = pic.reduced(12.0f).removeFromBottom(5.0f);
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.fillRoundedRectangle(bar.expanded(3.0f), 5.5f);
            g.setColour(cyan);
            g.fillRoundedRectangle(bar.withWidth(juce::jmax(5.0f, bar.getWidth() * done)), 2.5f);
        }
        else if (over && !made)
        {
            g.setFont(font(12.0f, true));
            for (int i = 0; i < 2; ++i)
            {
                g.setColour(overButton == i ? cyan : juce::Colours::white);
                g.fillRoundedRectangle(button(i), 14.0f);
                g.setColour(dark);
                g.drawText(i == 0 ? juce::String(tx("Modifier")) : tx("Avant / après"), button(i), juce::Justification::centred, false);
            }
        }
        const auto t = r.reduced(10.0f, 5.0f);
        g.setColour(ui::text);
        g.setFont(font(13.0f, true));
        g.drawText(file.getFileNameWithoutExtension(), t, juce::Justification::topLeft, true);
        g.setColour(muted);
        g.setFont(font(11.5f));
        g.drawText(comma(juce::String((double) file.getSize() / 1048576.0, 1)) + tx(" Mo") + tx("  ·  clic droit : sous-titrer, partager"), t, juce::Justification::bottomLeft, true);
    }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; overButton = -1; repaint(); }
    void mouseMove(const juce::MouseEvent& e) override { if (const int in = buttonAt(e.position); in != std::exchange(overButton, in)) repaint(); }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!getLocalBounds().contains(e.getPosition())) return;
        const int b = e.mods.isPopupMenu() ? -1 : buttonAt(e.position);
        if (b == 0) onEdit();
        else if (b == 1) onReel();
        else onPick(e.mods.isPopupMenu());
    }
    const juce::File file;
    const bool made;  // already made from a clip
    juce::Image thumb;
    bool over = false;
    int overButton = -1;
    float done = -1.0f;
    std::function<void(bool)> onPick;
    std::function<void()> onReel, onEdit;
};

// No clip yet: the places they will take, what to do, and the button to begin
struct NoClips : juce::Component
{
    NoClips() { momentary(begin); begin.setToggleState(true, juce::dontSendNotification); addAndMakeVisible(begin); }
    void show(bool recording) { ready = recording; begin.setVisible(!ready); repaint(); }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const int cols = juce::jmax(1, getWidth() / 230);
        const float w = (r.getWidth() - 10.0f * (float) (cols - 1)) / (float) cols, h = w * 9.0f / 16.0f;
        for (int i = 0; (float) (i / cols) * (h + 56.0f) < r.getHeight(); ++i)
        {
            const float y = (float) (i / cols) * (h + 56.0f);
            g.setColour(juce::Colours::white.withAlpha(juce::jmax(0.0f, 0.045f * (1.0f - y / r.getHeight()))));
            g.fillRoundedRectangle((float) (i % cols) * (w + 10.0f), y, w, h, corner(12.0f));
        }
        auto c = r.withSizeKeepingCentre(juce::jmin(360.0f, r.getWidth()), 210.0f);
        const auto disc = c.removeFromTop(64.0f).withSizeKeepingCentre(64.0f, 64.0f);
        g.setColour(raised);
        g.fillEllipse(disc);
        drawIcon(g, "clip", disc.reduced(18.0f), cyan);
        g.setColour(text);
        g.setFont(font(18.0f, true));
        g.drawText(tx("Tes clips apparaîtront ici."), c.removeFromTop(46.0f), juce::Justification::centredBottom, false);
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawFittedText(ready ? tx("Joue normalement. Une belle action ? Appuie sur ta touche de clip : les dernières secondes arrivent ici.")
                               : tx("Allume l'enregistrement, joue, et garde tes meilleurs moments d'une seule touche."), c.removeFromTop(48.0f).toNearestInt(), juce::Justification::centred, 2, 1.0f);
    }
    void resized() override { begin.setBounds(getLocalBounds().withSizeKeepingCentre(230, 46).translated(0, 84)); }

    Pill begin { tx("Activer les clips"), Pill::Look::grad };
    bool ready = false;
};

// "Clips" tab: the recorder and its settings on the left, the saved clips on the right
struct ClipsPage : juce::Component
{
    explicit ClipsPage(juce::PropertiesFile& p) : ear(p, {}, vv::micReader), props(p)
    {
        s.seconds = juce::jlimit(15, kLongest, props.getIntValue("clipSeconds", 30));
        s.height = props.getIntValue("clipHeight", 1080) > 720 ? 1080 : 720;
        s.fps = props.getIntValue("clipFps", 60) > 30 ? 60 : 30;
        s.mic = props.getBoolValue("clipMic", false);
        s.ear = juce::jlimit(0, 3, props.getIntValue("clipAuto", 0));
        device = props.getValue("clipScreen");
        styleLabel(heading, 26.0f, text, true);
        heading.setText("Clips", juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        hint({});
        styleLabel(state, 13.0f, muted, false, juce::Justification::topLeft);
        state.setMinimumHorizontalScale(1.0f);
        length.onKept = [this] { onLongest(); };
        none.begin.onClick = [this] { on.triggerClick(); };
        on.setToggleState(props.getBoolValue("clipOn", false), juce::dontSendNotification);
        on.onClick = [this] { changed(); };
        gameOnly.detail = tx("Rien n'est capturé sur le bureau");
        gameOnly.setToggleState(props.getBoolValue("clipGameOnly", true), juce::dontSendNotification);
        gameOnly.onClick = [this] { changed(); };
        mic.detail = tx("Ajoute ta voix au son du jeu");
        mic.setToggleState(s.mic, juce::dontSendNotification);
        mic.onClick = [this]
        {
            s.mic = mic.getToggleState();
            changed();
            const bool blocked = s.mic && micIsRefused();
            mic.detail = blocked ? tx("Bloqué par Windows : autorise-le en bas de la page") : tx("Ajoute ta voix au son du jeu");
            mic.repaint();
            if (blocked) juce::URL("ms-settings:privacy-microphone").launchInDefaultBrowser();
        };
        momentary(save);
        save.onClick = [this] { if (onSave) onSave(); };
        momentary(again);
        again.onClick = [this] { if (onReplay) onReplay(); };
        momentary(word);
        word.setToggleState(ear.has("clip"), juce::dontSendNotification);
        word.onClick = [this] { openWord(); };
        momentary(montage);
        montage.setToggleState(true, juce::dontSendNotification);
        montage.onClick = [this] { if (onBestOf) onBestOf(); };
        momentary(folder);
        folder.onClick = [] { dir().createDirectory(); dir().revealToUser(); };
        screens.lit = [this](const juce::String& d) { return d == device; };
        screens.onPick = [this](const juce::String& d) { device = d; changed(); };
        view.setViewedComponent(&grid, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &on, &state, &length, &quality, &rate, &automatic, &heard, &gameOnly, &mic, &screens, &save, &again, &word, &montage, &folder, &view, &none })
            addAndMakeVisible(c);
        styleLabel(heard, 12.0f, muted, false, juce::Justification::topLeft);
        heard.setMinimumHorizontalScale(1.0f);
        show();
    }
    ~ClipsPage() override
    {
        leaving = true;
        maker.removeAllJobs(true, 10000);
        pool.removeAllJobs(true, 5000);
    }

    // The filtered video of a clip, beside it, in the background; done: the new file, or none when it failed
    bool isMaking() const { return making != juce::File(); }
    template <class How>  // vv::Reel or vv::Edit
    void make(const juce::File& f, How how, bool (*work)(const juce::File&, const juce::File&, const How&), const char* end, std::function<void(const juce::File&)> finished)
    {
        const auto to = f.getSiblingFile(f.getFileNameWithoutExtension() + end + ".mp4").getNonexistentSibling();
        making = f;
        dropped = false;
        juce::Component::SafePointer<ClipsPage> self(this);
        auto show = [self](float at)
        {
            if (self == nullptr) return;
            self->made = at;
            if (self->best != nullptr) self->best->told(at);
            for (auto& t : self->tiles) if (t->file == self->making) { t->done = at; t->repaint(); }
        };
        show(0.0f);
        maker.addJob([self, f, to, how, work, show, finished, last = -1, quit = &leaving, drop = &dropped]() mutable
        {
            how.progress = [&](float at)
            {
                if (const int now = (int) (at * 100.0f); now != std::exchange(last, now)) juce::MessageManager::callAsync([show, at] { show(at); });
                return !*quit && !*drop;
            };
            const bool ok = work(f, to, how);
            if (*quit) return;
            juce::MessageManager::callAsync([self, show, to, ok, finished]
            {
                if (self == nullptr) return;
                show(-1.0f);
                self->making = juce::File();
                self->refresh();
                finished(ok ? to : juce::File());
            });
        });
    }

    static juce::File dir() { return juce::File::getSpecialLocation(juce::File::userMoviesDirectory).getChildFile("VX Optic"); }
    static constexpr const char* kAuto = "Auto ";
    static constexpr int kKept = 20, kLongest = 180;  // the longest clip is kept for Boosters and Premium
    // may: this account gets it. sure: the site said so, not only what is remembered
    void allowLongest(bool may, bool sure)
    {
        length.keep(4, !may);
        if (!may && sure && s.seconds > 120) { s.seconds = 120; changed(); }
    }
    // The clips that saved themselves would fill the disk: the oldest go to the bin, unless the user gave them a name
    static void tidy()
    {
        auto files = dir().findChildFiles(juce::File::findFiles, false, juce::String(kAuto) + "20*.mp4");
        std::sort(files.begin(), files.end(), [](auto& a, auto& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
        files.removeIf([](const juce::File& f) { return ClipTile(f).made; });
        for (int i = kKept; i < files.size(); ++i) files[i].moveToTrash();
    }
    static juce::File newFile(const juce::String& start = "Clip ") { return dir().getNonexistentChildFile(start + juce::Time::getCurrentTime().formatted("%Y-%m-%d %Hh%Mm%S"), ".mp4"); }

    void changed()
    {
        props.setValue("clipOn", on.getToggleState());
        props.setValue("clipGameOnly", gameOnly.getToggleState());
        props.setValue("clipSeconds", s.seconds);
        props.setValue("clipHeight", s.height);
        props.setValue("clipFps", s.fps);
        props.setValue("clipMic", s.mic);
        props.setValue("clipAuto", s.ear);
        props.setValue("clipScreen", device);
        show();
        if (onChange) onChange();
    }

    // Said yes to it after a game: they save themselves too, so that the best-of has something to make
    void begin()
    {
        s.ear = 2;
        s.mic = false;  // as the question said
        mic.setToggleState(false, juce::dontSendNotification);
        on.setToggleState(true, juce::dontSendNotification);
        changed();
    }

    void show()
    {
        length.set(juce::Array<int> { 15, 30, 60, 120, kLongest }.indexOf(s.seconds));
        quality.set(s.height > 720 ? 1 : 0);
        rate.set(s.fps > 30 ? 1 : 0);
        automatic.set(s.ear);
        none.show(on.getToggleState());
        heard.setText(s.ear == 0 ? tx("Le clip se sauve tout seul quand tu cries ou quand ça tire fort.")
                                 : tx("Écoute le jeu et ton micro : un gros bruit, un cri, et c'est sauvé. Garde les ") + juce::String(kKept) + tx(" derniers ; renomme un clip pour le garder toujours."), juce::dontSendNotification);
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
        std::vector<std::pair<juce::Time, juce::File>> files;  // the dates come with the folder's list: asked again file by file, a full folder froze the page
        for (auto& e : juce::RangedDirectoryIterator(dir(), false, "*.mp4")) files.emplace_back(e.getModificationTime(), e.getFile());
        std::sort(files.begin(), files.end(), [](auto& a, auto& b) { return a.first > b.first; });
        files.resize(juce::jmin<size_t>(files.size(), 60));  // shortcut: the 60 newest; the folder button shows the rest
        tiles.clear();
        for (auto& [date, f_] : files)
        {
            const auto f = f_;
            auto t = std::make_unique<ClipTile>(f);
            t->onPick = [this, f](bool menu) { if (menu) options(f); else f.startAsProcess(); };
            t->onReel = [this, f] { if (onReel) onReel(f, true); };
            t->onEdit = [this, f] { if (onEdit) onEdit(f); };
            t->done = f == making ? made : -1.0f;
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
                        if (self->best != nullptr) self->best->repaint();
                    });
                });
            }
            grid.addAndMakeVisible(*t);
            tiles.push_back(std::move(t));
        }
        none.setVisible(tiles.empty());
        montage.setVisible(hasClips());
        resized();
    }

    // The window is out of sight: the previews are asked again when it comes back
    void forget() { thumbs.clear(); tiles.clear(); }

    void options(const juce::File& f)
    {
        juce::PopupMenu m;
        m.addItem(1, tx("Lire"));
        if (!ClipTile(f).made)
        {
            m.addItem(8, tx("Modifier"));
            m.addItem(6, tx("Vidéo TikTok : avant / après le filtre"));
            m.addItem(7, tx("Copie avec le filtre"));
        }
        m.addItem(9, tx("Sous-titres TikTok"));
        m.addItem(5, tx("Partager sur le forum"));
        m.addItem(2, tx("Voir dans le dossier"));
        m.addItem(3, tx("Renommer"));
        m.addItem(4, tx("Mettre à la corbeille"));
        juce::Component::SafePointer<ClipsPage> self(this);
        m.showMenuAsync(juce::PopupMenu::Options().withStandardItemHeight(32), [self, f](int r)
        {
            if (self == nullptr) return;
            if (r == 1) f.startAsProcess();
            if (r == 2) f.revealToUser();
            if (r == 5 && self->onShare) self->onShare(f);
            if (r == 9 && self->onCaption) self->onCaption(f);
            if ((r == 6 || r == 7) && self->onReel) self->onReel(f, r == 6);
            if (r == 8 && self->onEdit) self->onEdit(f);
            if (r == 3 && self->onRename) self->onRename(f);
            if (r == 4) { f.moveToTrash(); self->refresh(); }
        });
    }

    void paint(juce::Graphics& g) override
    {
        paintCard(g, left.toFloat());
        paintCard(g, right.toFloat());
    }

    // Allowed in Windows since it was refused: only a new start brings it back
    bool micIsBack() { return refused && micRight.back(); }
    bool micIsRefused() { return refused = vv::micRefused(); }

    // The word that keeps the clip, over the whole page as well
    void openWord()
    {
        wordView = std::make_unique<WordView>(ear, [](bool good) { chime(good ? vv::Chime::on : vv::Chime::off); }, "clip", juce::String());
        wordView->onClose = [self = juce::Component::SafePointer<ClipsPage>(this)]
        {
            juce::MessageManager::callAsync([self] { if (self != nullptr) self->closeWord(); });
        };
        if (micIsRefused()) wordView->micIsRefused();
        addAndMakeVisible(*wordView);
        wordView->setBounds(getLocalBounds());
    }
    void closeWord() { wordView = nullptr; word.setToggleState(ear.has("clip"), juce::dontSendNotification); }
    void visibilityChanged() override { if (!isVisible()) closeWord(); }

    // The best-of, over the whole page: the clips as they were recorded, newest first; those of this week are taken, the ten last ones when there are few
    void openBest(BestOfView::Filter filter, bool free)
    {
        juce::Array<juce::File> files;
        int week = 0;
        for (auto& t : tiles)
            if (!t->made && files.size() < 40)
            {
                files.add(t->file);
                week += t->file.getLastModificationTime() > juce::Time::getCurrentTime() - juce::RelativeTime::days(7) ? 1 : 0;
            }
        best = std::make_unique<BestOfView>(files, juce::jlimit(juce::jmin(10, files.size()), 20, week), [this](const juce::File& f) { return thumbOf(f); }, std::move(filter), free);
        addAndMakeVisible(*best);
        best->setBounds(getLocalBounds());
        best->grabKeyboardFocus();
    }
    void closeBest() { best = nullptr; }
    bool hasClips() const { return std::any_of(tiles.begin(), tiles.end(), [](auto& t) { return !t->made; }); }  // recorded, not made from others
    BestOfView* bestView() const { return best.get(); }

    // The editor, over the whole page
    void edit(std::unique_ptr<ClipEditor> e)
    {
        editor = std::move(e);
        if (editor == nullptr) return;
        addAndMakeVisible(*editor);
        editor->setBounds(getLocalBounds());
        editor->grabKeyboardFocus();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        if (editor != nullptr) editor->setBounds(r);
        if (wordView != nullptr) wordView->setBounds(r);
        if (best != nullptr) best->setBounds(r);
        heading.setBounds(r.removeFromTop(36));
        sub.setBounds(r.removeFromTop(22));
        r.removeFromTop(18);
        left = r.removeFromLeft(juce::jmin(380, r.getWidth() * 4 / 9));
        r.removeFromLeft(16);
        right = r;
        auto l = left.reduced(20, 14);
        on.setBounds(l.removeFromTop(34));
        state.setBounds(l.removeFromTop(52));
        auto foot = l.removeFromBottom(46).expanded(3, 0);
        save.setBounds(foot);
        l.removeFromBottom(2);
        foot = l.removeFromBottom(44).expanded(3, 0);
        word.setBounds(foot.removeFromRight(foot.getWidth() / 2));
        again.setBounds(foot);
        l.removeFromBottom(8);
        for (auto* c : { &length, &quality, &rate }) { c->setBounds(l.removeFromTop(36)); l.removeFromTop(6); }
        automatic.setBounds(l.removeFromTop(36));
        heard.setBounds(l.removeFromTop(s.ear > 0 ? 48 : 34).withTrimmedLeft(2));
        l.removeFromTop(6);
        gameOnly.setBounds(l.removeFromTop(36));
        l.removeFromTop(12);
        mic.setBounds(l.removeFromTop(36));
        l.removeFromTop(12);
        screens.setBounds(l.withHeight(juce::jmin(150, l.getHeight())));
        screens.setVisible(screens.getHeight() > 50);
        auto q = right.reduced(18, 14);
        auto head = q.removeFromTop(40);
        folder.setBounds(head.removeFromRight(160));
        montage.setBounds(head.removeFromLeft(juce::jmin(220, head.getWidth())));
        q.removeFromTop(10);
        view.setBounds(q);
        none.setBounds(q);
        const int cols = juce::jmax(1, q.getWidth() / 230), w = (q.getWidth() - 10 - (cols - 1) * 10) / cols, h = w * 9 / 16 + 46;
        for (int i = 0; i < (int) tiles.size(); ++i) tiles[(size_t) i]->setBounds((i % cols) * (w + 10), (i / cols) * (h + 10), w, h);
        grid.setSize(q.getWidth() - 10, ((int) tiles.size() + cols - 1) / cols * (h + 10));
    }

    vv::ClipSettings s;
    juce::String device;
    Switch on { tx("Enregistrement des clips") }, gameOnly { tx("Seulement en plein écran") }, mic { tx("Micro") };
    Pill save { tx("Sauver le clip"), Pill::Look::grad };
    std::atomic<bool> dropped { false };  // the video being made is no longer wanted: said here, it stops at the next picture
    Pill again { "Killcam" };
    std::function<void()> onChange, onSave, onReplay, onLongest, onBestOf;
    vx::WordEar ear;                      // it only listens while the clips record, and only once a word was taught
    std::unique_ptr<WordView> wordView;
    vx::MicRight micRight;
    bool refused = false;  // the microphone, by Windows
    std::function<void(const juce::File&)> onRename, onShare, onEdit, onCaption;
    std::function<void(const juce::File&, bool vertical)> onReel;

private:
    juce::PropertiesFile& props;
    juce::Label heading, sub, state, heard;
    NoClips none;
    Choice automatic { tx("Clip auto"), { tx("Non"), tx("Peu"), "Normal", tx("Souvent") }, [this](int i) { s.ear = i; changed(); resized(); } };
    Choice length { tx("Durée"), { "15 s", "30 s", "1 min", "2 min", "3 min" }, [this](int i) { s.seconds = juce::Array<int> { 15, 30, 60, 120, kLongest }[i]; changed(); } };
    Choice quality { tx("Qualité"), { "720p", "1080p" }, [this](int i) { s.height = i ? 1080 : 720; changed(); } };
    Choice rate { tx("Images"), { "30 FPS", "60 FPS" }, [this](int i) { s.fps = i ? 60 : 30; changed(); } };
    ScreenMap screens;
    Pill folder { tx("Ouvrir le dossier") }, montage { tx("Monter un best-of"), Pill::Look::grad }, word { tx("Mot magique"), Pill::Look::chan };
    Scroller view;
    juce::Component grid;
    std::vector<std::unique_ptr<ClipTile>> tiles;
    std::map<juce::String, juce::Image> thumbs;
    juce::Rectangle<int> left, right;
    juce::File making;    // the clip whose video is being made, and how far it is
    float made = -1.0f;
    std::atomic<bool> leaving { false };
    juce::ThreadPool pool { 1 }, maker { 1 };
    std::unique_ptr<ClipEditor> editor;
    std::unique_ptr<BestOfView> best;
};
}
