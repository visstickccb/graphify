#pragma once
#include "Theme.h"

// Forum of shared configs, used by Visxeur Audio and Visxeur Vision (same site, same accounts)
namespace ui
{
// Message for a failed site call
inline juce::String apiError(int status, const juce::var& r)
{
    if (r["erreur"].toString().isNotEmpty()) return r["erreur"].toString();
    return status == 0 ? tx("Pas de connexion au site Visxeur.") : tx("Erreur du site (") + juce::String(status) + ")";
}

inline const juce::Colour ceoRed { 0xffff2b2b }, premiumGold { 0xffffd23f };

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

// Author with rank: CEO in thick red, Premium in gold with a crown prefix, others grey
inline void drawAuthor(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& name, const juce::String& rank)
{
    if (rank == "ceo")
    {
        const auto t = "CEO  " + name;
        g.setColour(ceoRed);
        g.setFont(font(15.0f, true).withExtraKerningFactor(0.02f));
        g.drawText(t, r, juce::Justification::centredLeft, true);
        g.drawText(t, r.translated(0.6f, 0.0f), juce::Justification::centredLeft, true);  // extra weight
    }
    else if (rank == "premium")
    {
        drawCrown(g, r.removeFromLeft(16.0f).withSizeKeepingCentre(16.0f, 12.0f), premiumGold);
        r.removeFromLeft(6.0f);
        g.setColour(premiumGold);
        g.setFont(font(15.0f, true));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour(muted);
        g.setFont(font(15.0f));
        g.drawText(name, r, juce::Justification::centredLeft, true);
    }
}

// Round icon button that draws a trash can; used by the CEO to remove a config
struct TrashButton : juce::Button
{
    TrashButton() : juce::Button("Supprimer") { setClickingTogglesState(false); }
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
    explicit ForumItem(const juce::var& c) : installBtn("Installer", Pill::Look::grad)
    {
        id = (int) c["id"];
        title = c["titre"].toString();
        author = c["auteur"].toString();
        rank = c["rang"].toString();
        sound = c["type"].toString() == "soundboard";
        const auto when = juce::Time((juce::int64) (double) c["cree"]);
        const auto tail = tx("   ·   ") + juce::String((int) c["installs"]) + tx(" installation(s)   ·   ") + when.formatted("%d/%m/%Y");
        info = sound ? tx("Soundboard   ·   ") + juce::String((int) c["sons"]) + tx(" son(s)") + tail
             : c["type"].toString() == "vision" ? tx("Profil d'écran") + tail
                     : tx("Micro : ") + (c["micro"].toString().isNotEmpty() ? c["micro"].toString() : juce::String("?"))
                       + tx("   ·   Casque : ") + (c["casque"].toString().isNotEmpty() ? c["casque"].toString() : juce::String("?")) + tail;
        likeBtn.liked = (bool) c["aime"];
        likeBtn.count = (int) c["likes"];
        likeBtn.onClick = [this] { if (onLike) onLike(*this); };
        addAndMakeVisible(likeBtn);
        momentary(installBtn);
        installBtn.setToggleState(true, juce::dontSendNotification);  // filled gradient look
        installBtn.onClick = [this] { if (onInstall) onInstall(id, title, sound); };
        delBtn.setTooltip(tx("Supprimer cette config"));
        delBtn.onClick = [this] { if (onDelete) onDelete(id, title); };
        addAndMakeVisible(installBtn);
        addChildComponent(delBtn);
        delBtn.setVisible((bool) c["supprimable"]);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced(2.0f, 6.0f);
        paintCard(g, r);
        auto t = r.reduced(22.0f, 14.0f).withTrimmedRight(340.0f);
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
    bool sound = false;
    juce::String title, author, rank, info;
    Pill installBtn;
    TrashButton delBtn;
    LikeButton likeBtn;
    std::function<void(ForumItem&)> onLike;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

// Everyone reads; Premium (and the CEO) share their config with "Config" and install the others'.
// sounds = false (Visxeur Vision): no soundboard button.
struct ForumPage : juce::Component
{
    explicit ForumPage(bool withSounds = true)
        : shareBtn("Config", Pill::Look::grad), soundBtn("Soundboard", Pill::Look::grad), reloadBtn("Actualiser"),
          recentBtn(tx("Récents"), Pill::Look::chan), popularBtn("Populaires", Pill::Look::chan), sounds(withSounds)
    {
        for (auto* b : { &recentBtn, &popularBtn })
        {
            momentary(*b);
            addAndMakeVisible(b);
        }
        recentBtn.setToggleState(true, juce::dontSendNotification);
        recentBtn.onClick = [this] { setSort(false); };
        popularBtn.onClick = [this] { setSort(true); };
        styleLabel(heading, 22.0f, text, true);
        heading.setText("Forum", juce::dontSendNotification);
        styleLabel(sub, 13.0f, muted);
        sub.setText(sounds ? tx("Les réglages et les soundboards partagés par la communauté. Publier et installer : Premium.")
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
                list.addAndMakeVisible(*it);
                items.push_back(std::move(it));
            }
        setStatus(items.empty() ? (sounds ? tx("Rien pour l'instant. Sois le premier à partager ta config ou ta soundboard.")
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
        shareBtn.setAlpha(p ? 1.0f : 0.55f);
        soundBtn.setAlpha(p ? 1.0f : 0.55f);
        for (auto& it : items) it->installBtn.setAlpha(p ? 1.0f : 0.55f);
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
    juce::Viewport view;
    juce::Component list;
    std::vector<std::unique_ptr<ForumItem>> items;
    bool premium = false, popular = false;
    const bool sounds;
    std::function<void(const juce::String&, const juce::var&, std::function<void(int, juce::var)>)> call;  // the account's site call
    std::function<void(const juce::String&)> onError;
    std::function<void(bool)> onShare;  // true = soundboard
    std::function<void()> onReload;
    std::function<void(int, juce::String, bool)> onInstall;
    std::function<void(int, juce::String)> onDelete;
};

} // namespace ui
