#pragma once
#include "Theme.h"

// Forum of shared configs, used by Visxeur Audio and Visxeur Vision (same site, same accounts)
namespace ui
{
// Message for a failed site call
inline juce::String apiError(int status, const juce::var& r)
{
    if (r["erreur"].toString().isNotEmpty()) return tx(r["erreur"].toString());
    return status == 0 ? tx("Pas de connexion au site Visxeur.") : tx("Erreur du site (") + juce::String(status) + ")";
}

// Small crown, the Premium prefix
inline void drawCrown(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    p.startNewSubPath(x, y + h * 0.85f);
    p.lineTo(x, y + h * 0.25f);
    p.lineTo(x + w * 0.3f, y + h * 0.55f);
    p.lineTo(x + w * 0.5f, y);
    p.lineTo(x + w * 0.7f, y + h * 0.55f);
    p.lineTo(x + w, y + h * 0.25f);
    p.lineTo(x + w, y + h * 0.85f);
    p.closeSubPath();
    g.setColour(c);
    g.fillPath(p);
    g.fillRect(x, y + h * 0.9f, w, h * 0.1f);
}

// Author in the colour of their grade: Creator and Staff say so before the name, Premium has a crown, Basic stays grey
inline void drawAuthor(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& rank)
{
    const auto grade = gradeOf(rank);
    if (rank == "ceo" || rank == "staff" || rank == "streamer")
    {
        const auto t = grade.name + "  " + name;
        g.setColour(grade.colour);
        g.setFont(font(15.0f, true).withExtraKerningFactor(0.02f));
        g.drawText(t, r, juce::Justification::centredLeft, true);
        g.drawText(t, r.translated(0.6f, 0.0f), juce::Justification::centredLeft, true);  // extra weight
    }
    else if (rank == "premium")
    {
        drawCrown(g, r.removeFromLeft(16.0f).withSizeKeepingCentre(16.0f, 12.0f), grade.colour);
        r.removeFromLeft(6.0f);
        g.setColour(grade.colour);
        g.setFont(font(15.0f, true));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour(rank == "booster" ? grade.colour : muted);
        g.setFont(font(15.0f));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
}

// Round icon button that draws a trash can; used by the Creator to remove a config
struct TrashButton : juce::Button
{
    TrashButton() : juce::Button(tx("Supprimer")) { setClickingTogglesState(false); }
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        g.setColour(hot.withAlpha(down ? 0.32f : over ? 0.22f : 0.14f));
        g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
        g.setColour(hot.withAlpha(over ? 0.9f : 0.6f));
        g.drawRoundedRectangle(r, r.getHeight() * 0.5f, 1.0f);
        auto c = r.getCentre();
        const float w = 11.0f, h = 12.0f;
        juce::Rectangle<float> body(c.x - w / 2, c.y - h / 2 + 2.0f, w, h - 2.0f);
        g.setColour(hot);
        g.drawRoundedRectangle(body, 1.5f, 1.4f);                              // can
        g.drawLine(c.x - w / 2 - 2.0f, body.getY(), c.x + w / 2 + 2.0f, body.getY(), 1.4f);  // lid
        g.drawLine(c.x - 2.0f, body.getY() - 3.0f, c.x + 2.0f, body.getY() - 3.0f, 1.4f);    // handle
        for (float dx : { -3.0f, 0.0f, 3.0f }) g.drawLine(c.x + dx, body.getY() + 3.0f, c.x + dx, body.getBottom() - 2.0f, 1.0f);  // ribs
    }
    std::function<void()> onPress;
};

// Thumbs-up pill: filled with the brand gradient once liked, with the count
struct LikeButton : juce::Button
{
    LikeButton() : juce::Button(tx("J'aime")) { setClickingTogglesState(false); setTooltip(tx("J'aime ce partage")); }
    void paintButton(juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        if (liked) { g.setGradientFill(gradientH(r)); g.setOpacity(0.25f); }
        else g.setColour(juce::Colours::white.withAlpha(over ? 0.09f : 0.05f));
        g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
        g.setOpacity(1.0f);
        g.setColour(liked ? magenta : juce::Colours::white.withAlpha(0.14f));
        g.drawRoundedRectangle(r, r.getHeight() * 0.5f, 1.0f);
        // heart from two arcs and a point
        const auto h = juce::Rectangle<float>(14.0f, 13.0f).withCentre({ r.getX() + 20.0f, r.getCentreY() });
        juce::Path p;
        p.startNewSubPath(h.getCentreX(), h.getBottom());
        p.cubicTo(h.getX() - 2.0f, h.getY() + h.getHeight() * 0.55f, h.getX() + 1.0f, h.getY() - 3.0f, h.getCentreX(), h.getY() + 3.5f);
        p.cubicTo(h.getRight() - 1.0f, h.getY() - 3.0f, h.getRight() + 2.0f, h.getY() + h.getHeight() * 0.55f, h.getCentreX(), h.getBottom());
        p.closeSubPath();
        if (liked) { g.setGradientFill(gradientH(h)); g.fillPath(p); }
        else { g.setColour(over ? ui::text : muted); g.strokePath(p, juce::PathStrokeType(1.4f)); }
        g.setColour(liked ? ui::text : muted);
        g.setFont(font(13.0f, true));
        g.drawText(juce::String(count), r.withTrimmedLeft(32.0f), juce::Justification::centredLeft, false);
    }
    bool liked = false;
    int count = 0;
};

struct ForumItem : juce::Component
{
    explicit ForumItem(const juce::var& c) : installBtn(tx("Installer"), Pill::Look::grad)
    {
        id = (int) c["id"];
        title = c["titre"].toString();
        author = c["auteur"].toString();
        rank = c["rang"].toString();
        sound = c["type"].toString() == "soundboard";
        clip = c["type"].toString() == "clip";
        open = (bool) c["officiel"];
        const auto when = juce::Time((juce::int64) (double) c["cree"]);
        const auto tail = tx("   ·   ") + juce::String((int) c["installs"]) + tx(" installation(s)   ·   ") + when.formatted("%d/%m/%Y");
        const int secs = (int) c["duree"];
        info = clip ? juce::String(secs / 60) + ":" + juce::String(secs % 60).paddedLeft('0', 2) + tx("   ·   ") + juce::String((int) c["installs"]) + tx(" vue(s)   ·   ") + when.formatted("%d/%m/%Y")
             : sound ? tx("Soundboard   ·   ") + juce::String((int) c["sons"]) + tx(" son(s)") + tail
             : c["type"].toString() == "cross" ? tx("Réticule") + tail
             : c["type"].toString() == "vision" ? (open ? tx("Profil officiel, gratuit") : tx("Profil d'écran")) + tail
                     : tx("Micro : ") + (c["micro"].toString().isNotEmpty() ? c["micro"].toString() : juce::String("?"))
                       + tx("   ·   Casque : ") + (c["casque"].toString().isNotEmpty() ? c["casque"].toString() : juce::String("?")) + tail;
        likeBtn.liked = (bool) c["aime"];
        likeBtn.count = (int) c["likes"];
        likeBtn.onClick = [this] { if (onLike) onLike(*this); };
        addAndMakeVisible(likeBtn);
        momentary(installBtn);
        installBtn.setToggleState(true, juce::dontSendNotification);  // filled gradient look
        installBtn.onClick = [this] { if (onInstall) onInstall(id, title, sound); };
        if (clip) installBtn.setButtonText(tx("Regarder"));
        delBtn.setTooltip(clip ? tx("Supprimer ce clip") : tx("Supprimer cette config"));
        delBtn.onClick = [this] { if (onDelete) onDelete(id, title); };
        addAndMakeVisible(installBtn);
        addChildComponent(delBtn);
        delBtn.setVisible((bool) c["supprimable"]);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(2.0f, 6.0f);
        paintCard(g, r);
        auto t = r.reduced(22.0f, 14.0f).withTrimmedRight(clip ? 300.0f : 340.0f);
        if (clip || picture.isValid())
        {
            const auto pic = juce::Rectangle<float>(r.getX() + 8.0f, r.getY() + 8.0f, (r.getHeight() - 16.0f) * 16.0f / 9.0f, r.getHeight() - 16.0f);
            t.setLeft(pic.getRight() + 18.0f);
            juce::Path p;
            p.addRoundedRectangle(pic, corner(10.0f));
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(p);
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.fillRect(pic);
            g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            g.setOpacity(1.0f);
            if (picture.isValid()) g.drawImage(picture, pic, juce::RectanglePlacement::fillDestination);
        }
        g.setColour(text);
        g.setFont(font(17.0f, true));
        g.drawText(title, t.removeFromTop(24.0f), juce::Justification::centredLeft, true);
        drawAuthor(g, t.removeFromTop(22.0f), author, rank);
        g.setColour(muted);
        g.setFont(font(12.5f));
        g.drawText(info, t.removeFromTop(20.0f), juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(20, 0);
        installBtn.setBounds(r.removeFromRight(120).withSizeKeepingCentre(120, 38));
        r.removeFromRight(8);
        likeBtn.setBounds(r.removeFromRight(74).withSizeKeepingCentre(74, 38));
        r.removeFromRight(8);
        delBtn.setBounds(r.removeFromRight(44).withSizeKeepingCentre(40, 40));
    }

    int id = 0;
    bool sound = false, clip = false, open = false;  // open: anyone can install it
    juce::Image picture;  // a clip's, or what a screen profile does
    juce::String title, author, rank, info;
    Pill installBtn;
    TrashButton delBtn;
    LikeButton likeBtn;
    std::function<void(ForumItem&)> onLike;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

// Everyone reads; Premium (and above) share their config with "Config" and install the others'.
// sounds = false (VX Optic): no soundboard button. withClips: three lists, profiles, crosshairs and clips
struct ForumPage : juce::Component
{
    enum Kind { profiles, crosshairs, clips };

    explicit ForumPage(bool withSounds = true, bool withClips = false)
        : shareBtn(tx("Config"), Pill::Look::grad), soundBtn("Soundboard", Pill::Look::grad), reloadBtn(tx("Actualiser")),
          recentBtn(tx("Récents"), Pill::Look::chan), popularBtn(tx("Populaires"), Pill::Look::chan), sounds(withSounds)
    {
        for (auto* b : { &recentBtn, &popularBtn, &profilesBtn, &crossBtn, &clipsBtn })
        {
            momentary(*b);
            addAndMakeVisible(b);
        }
        for (auto* b : { &profilesBtn, &crossBtn, &clipsBtn }) b->setVisible(withClips);
        profilesBtn.setToggleState(true, juce::dontSendNotification);
        profilesBtn.onClick = [this] { setKind(profiles); };
        crossBtn.onClick = [this] { setKind(crosshairs); };
        clipsBtn.onClick = [this] { setKind(clips); };
        recentBtn.setToggleState(true, juce::dontSendNotification);
        recentBtn.onClick = [this] { setSort(false); };
        popularBtn.onClick = [this] { setSort(true); };
        styleLabel(heading, 22.0f, text, true);
        heading.setText("Forum", juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(sounds ? tx("Les réglages et les soundboards partagés par la communauté. Publier et installer : Premium.")
                           : withClips ? tx("Les profils officiels sont gratuits. Publier et installer ceux de la communauté : Premium.")
                           : tx("Les profils d'écran partagés par la communauté. Publier et installer : Premium."), juce::dontSendNotification);
        styleLabel(status, 14.0f, muted, false, juce::Justification::centred);
        for (auto* b : { &shareBtn, &soundBtn, &reloadBtn }) momentary(*b);
        shareBtn.setTooltip(tx("Partager ta config (titre, micro, casque et tous tes réglages)"));
        soundBtn.setTooltip(tx("Partager ta soundboard (10 sons max, 8 Mo au total)"));
        shareBtn.onClick = [this] { if (onShare) onShare(false); };
        soundBtn.onClick = [this] { if (onShare) onShare(true); };
        reloadBtn.onClick = [this] { if (onReload) onReload(); };
        view.setViewedComponent(&list, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(8);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &shareBtn, &soundBtn, &reloadBtn, &view, &status })
            addAndMakeVisible(c);
        setStatus(tx("Chargement…"));
    }

    void setStatus(const juce::String& t) { status.setText(t, juce::dontSendNotification); status.setVisible(t.isNotEmpty()); }

    void setItems(const juce::var& configs)
    {
        items.clear();
        if (auto* arr = configs.getArray())
            for (auto& c : *arr)
            {
                auto it = std::make_unique<ForumItem>(c);
                it->onInstall = [this](int i, juce::String t, bool snd) { if (onInstall) onInstall(i, t, snd); };
                it->onDelete = [this](int i, juce::String t) { if (onDelete) onDelete(i, t); };
                it->onLike = [this](ForumItem& item) { like(item); };
                if (it->clip && image)
                {
                    juce::Component::SafePointer<ForumItem> safe(it.get());
                    image("/visxeur/clip/" + juce::String(it->id) + ".jpg", [safe](juce::Image i) { if (safe != nullptr) { safe->picture = i; safe->repaint(); } });
                }
                if (!it->clip && draw) it->picture = draw(c["reglages"]);
                list.addAndMakeVisible(*it);
                items.push_back(std::move(it));
            }
        setStatus(items.empty() ? (kind == clips ? tx("Aucun clip pour l'instant. Sois le premier : onglet Clips, clic droit sur un clip, « Partager sur le forum ».")
                                   : kind == crosshairs ? tx("Rien pour l'instant. Sois le premier à partager ton réticule.")
                                   : sounds ? tx("Rien pour l'instant. Sois le premier à partager ta config ou ta soundboard.")
                                          : tx("Rien pour l'instant. Sois le premier à partager ton profil.")) : juce::String());
        layoutItems();
    }

    // What the list query adds: the order chosen with Récents / Populaires
    juce::String query() const { return popular ? "tri=populaires" : "tri=recents"; }

    void setSort(bool byPopularity)
    {
        popular = byPopularity;
        recentBtn.setToggleState(!popular, juce::dontSendNotification);
        popularBtn.setToggleState(popular, juce::dontSendNotification);
        if (onReload) onReload();
    }

    void setKind(Kind k)
    {
        kind = k;
        profilesBtn.setToggleState(k == profiles, juce::dontSendNotification);
        crossBtn.setToggleState(k == crosshairs, juce::dontSendNotification);
        clipsBtn.setToggleState(k == clips, juce::dontSendNotification);
        sub.setText(k == crosshairs ? tx("Les réticules de la communauté. Publier et installer : Premium.") : k == clips ? tx("Les clips de la communauté. Tout le monde peut partager les siens et liker.")
                      : tx("Les profils officiels sont gratuits. Publier et installer ceux de la communauté : Premium."), juce::dontSendNotification);
        shareBtn.setButtonText(k == profiles ? tx("Config") : tx("Partager"));
        shareBtn.setTooltip(k == clips ? tx("Partager un de tes clips") : k == crosshairs ? tx("Partager ton réticule") : tx("Partager ton profil"));
        setItems({});
        setStatus(tx("Chargement…"));
        if (onReload) onReload();
    }

    // Toggled on the site, then shown at once on the card (no reload of the list)
    void like(ForumItem& item)
    {
        if (!call) return;
        juce::Component::SafePointer<ForumItem> safe(&item);
        call("/visxeur/api/forum/" + juce::String(item.id) + "/aimer", juce::var(new juce::DynamicObject()), [this, safe](int st, juce::var r)
        {
            if (st != 200) { if (onError) onError(apiError(st, r)); return; }
            if (safe == nullptr) return;
            safe->likeBtn.liked = (bool) r["aime"];
            safe->likeBtn.count = (int) r["likes"];
            safe->likeBtn.repaint();
        });
    }

    void setPremium(bool p)
    {
        shareBtn.setAlpha(p || kind == clips ? 1.0f : 0.55f);
        soundBtn.setAlpha(p ? 1.0f : 0.55f);
        for (auto& it : items) it->installBtn.setAlpha(p || it->clip || it->open ? 1.0f : 0.55f);
        premium = p;
    }

    void resized() override
    {
        auto r = getLocalBounds();
        auto top = r.removeFromTop(64);
        reloadBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        top.removeFromRight(8);
        shareBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        top.removeFromRight(8);
        soundBtn.setVisible(sounds);
        if (sounds) soundBtn.setBounds(top.removeFromRight(130).withSizeKeepingCentre(130, 40));
        top.removeFromRight(16);
        popularBtn.setBounds(top.removeFromRight(110).withSizeKeepingCentre(110, 36));
        recentBtn.setBounds(top.removeFromRight(96).withSizeKeepingCentre(96, 36));
        heading.setBounds(top.removeFromTop(34));
        sub.setBounds(top);
        if (clipsBtn.isVisible())
        {
            auto row = r.removeFromTop(44).removeFromLeft(330);
            for (auto* b : { &profilesBtn, &crossBtn, &clipsBtn }) b->setBounds(row.removeFromLeft(110).withSizeKeepingCentre(106, 38));
        }
        r.removeFromTop(12);
        view.setBounds(r);
        status.setBounds(r.removeFromTop(60));
        layoutItems();
    }

    void layoutItems()
    {
        const int w = juce::jmax(300, view.getWidth() - 12), h = 104;
        for (size_t i = 0; i < items.size(); ++i) items[i]->setBounds(0, (int) i * h, w, h);
        list.setSize(w, (int) items.size() * h);
        setPremium(premium);
    }

    juce::Label heading, sub, status;
    Pill shareBtn, soundBtn, reloadBtn, recentBtn, popularBtn;
    Scroller view;
    juce::Component list;
    std::vector<std::unique_ptr<ForumItem>> items;
    bool premium = false, popular = false;
    Kind kind = profiles;  // the shown list
    Pill profilesBtn { tx("Profils"), Pill::Look::chan }, crossBtn { tx("Réticules"), Pill::Look::chan }, clipsBtn { "Clips", Pill::Look::chan };
    const bool sounds;
    std::function<juce::Image(const juce::var& settings)> draw;  // what a profile does to a picture (void: settings this account does not get)
    std::function<void(const juce::String&, std::function<void(juce::Image)>)> image;  // the account's picture call
    std::function<void(const juce::String&, const juce::var&, std::function<void(int, juce::var)>)> call;  // the account's site call
    std::function<void(const juce::String&)> onError;
    std::function<void(bool)> onShare;  // true = soundboard
    std::function<void()> onReload;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

} // namespace ui
