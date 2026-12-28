#pragma once
#include "Cards.h"
#include "ClipEditor.h"
#include "CrossDisplay.h"
#include "Preview.h"
#include "Screens.h"
#include "Account.h"

namespace ui
{
// Its colour, light enough to be seen on a card
inline juce::Colour crossColour(const aim::Values& v) { return juce::Colour::fromHSV(v[aim::hue] / 360.0f, v[aim::saturation] / 100.0f, juce::jmax(0.6f, v[aim::brightness] / 100.0f), 1.0f); }

// A crosshair at rest, as large as the box allows. ink: its shape alone, in that colour
inline void drawCross(juce::Graphics& g, aim::Values v, juce::Rectangle<float> box, juce::Colour ink = {})
{
    v[aim::spread] = 0;
    if (!ink.isTransparent()) { v[aim::outline] = 0; v[aim::opacity] = v[aim::outOpacity] = 100; }
    const float k = g.getInternalContext().getPhysicalPixelScaleFactor();
    const auto img = aim::render(v, k * juce::jmin(6.0f, box.getWidth() * 0.5f / (float) (aim::radius(v) - 2)));
    g.setColour(ink.isTransparent() ? juce::Colours::white : ink);
    g.drawImage(img, juce::Rectangle<float>((float) img.getWidth() / k, (float) img.getHeight() / k).withCentre(box.getCentre()), juce::RectanglePlacement::stretchToFit, !ink.isTransparent());
}

// The crosshair over the game: enlarged in the middle, as it really is in the corner. The mouse buttons do there what they do in game
struct CrossView : juce::Component
{
    void show(const aim::Values& v)
    {
        values = v;
        big = small = {};
        repaint();
    }
    void pick(int i) { scene = i; game = {}; repaint(); }
    void forget() { game = big = small = {}; }
    void visibilityChanged() override { if (!isVisible()) forget(); }
    void resized() override { forget(); }

    void mouseDown(const juce::MouseEvent& e) override { (e.mods.isPopupMenu() ? aims : fires) = true; repaint(); move.start(); }
    void mouseUp(const juce::MouseEvent&) override { aims = fires = false; repaint(); move.start(); }

    void paint(juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float k = g.getInternalContext().getPhysicalPixelScaleFactor();
        juce::Path round;
        round.addRoundedRectangle(r, corner(16.0f));
        if (game.isNull())
            game = Preview::crop(Preview::load(Preview::scenes()[(size_t) scene]), juce::roundToInt(r.getWidth() * k), juce::roundToInt(r.getHeight() * k));
        Preview::drawIn(g, round, game, r);

        // Enlarged by a whole number, so that moving a slider is seen: it only changes when there is no room left
        const float reach = (float) aim::radius(values), room = 0.36f * juce::jmin(r.getWidth(), r.getHeight());
        float zoom = 0.5f;
        for (float z : { 1.0f, 2.0f, 3.0f, 4.0f }) if (reach * z <= room) zoom = z;
        const bool hidden = aims && values[aim::adsHide] > 0.5f;
        const auto place = juce::Rectangle<float>(132.0f, 104.0f).withPosition(r.getRight() - 148.0f, r.getBottom() - 120.0f);
        const float extra = std::round(values[aim::spread] * open);
        if (big.isNull() || std::exchange(drawn, extra) != extra) { big = aim::render(values, zoom * k, extra); small = aim::render(values, 1.0f, extra); }
        auto put = [&](const juce::Image& img, juce::Rectangle<float> in)
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(in.toNearestInt());
            g.setOpacity(1.0f);
            const auto side = (float) img.getWidth() / k;
            // On a whole pixel: a crosshair drawn between two is blurred
            const auto at = juce::Point<float>(std::floor((in.getCentreX() - side * 0.5f) * k) / k, std::floor((in.getCentreY() - side * 0.5f) * k) / k);
            g.drawImage(img, juce::Rectangle<float>(side, side).withPosition(at));
        };
        if (!hidden) put(big, r);
        if (r.getHeight() < 260.0f) return;
        g.setColour(juce::Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(place, corner(12.0f));
        if (!hidden) put(small, place.withTrimmedBottom(24.0f));
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.setFont(font(11.5f, true));
        g.drawText(tx("Taille réelle"), place.withTop(place.getBottom() - 26.0f), juce::Justification::centred, false);
        Preview::tag(g, "x" + juce::String(zoom, zoom < 1.0f ? 1 : 0), r.getX() + 16.0f, r.getY() + 16.0f, 48.0f);
        g.setColour(juce::Colours::white.withAlpha(0.7f));
        g.setFont(font(10.5f));
        g.drawText(tx("Rust © Facepunch Studios"), r.reduced(16.0f, 10.0f), juce::Justification::bottomLeft, false);
    }

private:
    aim::Values values = aim::defaults();
    juce::Image game, big, small;
    int scene = 1;
    float open = 0.0f, drawn = 0.0f;  // how far the arms are, 0..1
    bool fires = false, aims = false;
    Motion move { *this, [this](float seconds)
    {
        open = fires ? juce::jmin(1.0f, open + 15.0f * seconds) : juce::jmax(0.0f, open - values[aim::recover] * 0.72f * seconds);
        repaint();
        return fires || open > 0.0f;
    } };
};

// Every setting of the crosshair, in the card on the right
struct CrossEditor : juce::Component
{
    static constexpr int kSlide = 40, kTitle = 34, kTile = 64;

    CrossEditor(std::function<void(int id, float value)> change, std::function<void(juce::Colour)> ink) : onChange(std::move(change))
    {
        for (int i = 0; i < (int) aim::shapes.size(); ++i)
        {
            tiles.push_back(std::make_unique<Tile>(tx(aim::shapes[(size_t) i]), [i](juce::Graphics& g, juce::Rectangle<float> r)
            {
                if (i == aim::imageShape && !aim::customImage().isValid()) { drawIcon(g, "plus", r.withSizeKeepingCentre(20.0f, 20.0f), muted); return; }
                auto v = aim::defaults();
                v[aim::shape] = (float) i;
                v[aim::size] = i == 0 || i == 3 || i == 4 ? 8.0f : 12.0f;
                drawCross(g, v, r.withSizeKeepingCentre(26.0f, 26.0f), i == aim::imageShape ? juce::Colour() : text);
            }));
            tiles.back()->onClick = [this, i] { onChange(aim::shape, (float) i); };
            addAndMakeVisible(*tiles.back());
        }
        for (auto c : { 0xffffffff, 0xff00ff00, 0xffb6ff00, 0xffffff00, 0xffff8000, 0xffff0000, 0xffff00ff, 0xffa060ff, 0xff00ffff, 0xff000000 })
        {
            inks.push_back(std::make_unique<Ink>(juce::Colour((juce::uint32) c)));
            inks.back()->onClick = [ink, k = inks.back()->colour] { ink(k); };
            addAndMakeVisible(*inks.back());
        }
        for (int id = aim::size; id < aim::count; ++id)
        {
            const auto& p = aim::params[(size_t) id];
            if (p.lo == 0 && p.hi == 1)
            {
                auto s = std::make_unique<Switch>(tx(p.label));
                s->onClick = [this, id, b = s.get()] { onChange(id, b->getToggleState() ? 1.0f : 0.0f); };
                addAndMakeVisible(*s);
                switches[id] = std::move(s);
                continue;
            }
            auto s = std::make_unique<Slide>(tx(p.label));
            s->slider.setRange(p.lo, p.hi, 1.0);
            s->slider.setDoubleClickReturnValue(true, p.def);
            s->slider.setTooltip(tx("Double-clic : valeur neutre"));
            s->slider.setTextValueSuffix(id == aim::hue ? tx("°") : id == aim::recover || id == aim::tall || id == aim::outTall ? juce::String() : (id >= aim::opacity && id <= aim::brightness) || id == aim::outlineOpacity || id == aim::outOpacity ? " %" : " px");
            if (id == aim::hue) s->slider.getProperties().set("id", vv::hue);  // its track shows the colours
            if (id == aim::tall || id == aim::outTall) s->slider.textFromValueFunction = [](double n) { return n < 0 ? tx("pareil") : juce::String((int) n) + " px"; };
            s->slider.onValueChange = [this, id, b = &s->slider] { onChange(id, (float) b->getValue()); };
            addAndMakeVisible(*s);
            slides[id] = std::move(s);
        }
        const char* names[] { "Forme", "Couleur", "Contour", "Traits du dehors", "Position", "En jeu" };
        for (size_t i = 0; i < titles.size(); ++i)
        {
            styleLabel(titles[i], 15.0f, text, true, juce::Justification::centredLeft);
            titles[i].setText(tx(names[i]), juce::dontSendNotification);
            addAndMakeVisible(titles[i]);
        }
    }

    void show(const aim::Values& v, std::function<bool(int shape)> allowed)
    {
        const int s = (int) v[aim::shape];
        for (int i = 0; i < (int) tiles.size(); ++i)
        {
            tiles[(size_t) i]->locked = !allowed(i);
            tiles[(size_t) i]->tier = aim::shapeTier(i);
            tiles[(size_t) i]->setToggleState(i == s, juce::dontSendNotification);
            tiles[(size_t) i]->repaint();
        }
        for (auto& i : inks)
        {
            auto c = v;
            aim::setColour(c, i->colour.getRed(), i->colour.getGreen(), i->colour.getBlue());
            aim::keepInRange(c);
            i->setToggleState(c == v, juce::dontSendNotification);
        }
        for (auto& [id, b] : switches) b->setToggleState(v[(size_t) id] > 0.5f, juce::dontSendNotification);
        for (auto& [id, b] : slides) b->slider.setValue(v[(size_t) id], juce::dontSendNotification);
        // What does nothing for this shape is faded
        const bool arms = s == 0 || s == 3 || s == 4, point = s == 1, image = s == aim::imageShape, opens = arms && v[aim::spread] > 0;
        auto use = [](juce::Component& c, bool on) { c.setEnabled(on); c.setAlpha(on ? 1.0f : 0.35f); };
        use(*slides[aim::thickness], !point && !image);
        use(*slides[aim::gap], arms);
        use(*slides[aim::dot], !point && !image);
        for (int id : { aim::tall, aim::outSize, aim::outTall }) use(*slides[id], s == 0 || s == 3);
        for (int id : { aim::outThickness, aim::outGap, aim::outOpacity }) use(*slides[id], aim::outer(v));
        use(*slides[aim::outlineOpacity], v[aim::outline] > 0 && !image);
        for (int id : { aim::hue, aim::saturation, aim::brightness, aim::outline }) use(*slides[id], !image);
        use(*slides[aim::spread], arms);
        use(*slides[aim::recover], opens);
        for (int id : { aim::spreadFire, aim::spreadMove }) use(*switches[id], opens);
    }

    static constexpr int kHeight = 6 * kTitle + 2 * (kTile + 8) + 38 + 19 * kSlide + 3 * 46 + 5 * 12;

    void resized() override
    {
        auto r = getLocalBounds();
        int part = 0;
        auto title = [&] { if (part > 0) r.removeFromTop(12); titles[(size_t) part++].setBounds(r.removeFromTop(kTitle).withTrimmedBottom(6)); };
        auto slide = [&](int id) { slides[id]->setBounds(r.removeFromTop(kSlide)); };
        auto flip = [&](int id) { switches[id]->setBounds(r.removeFromTop(46).reduced(5, 6)); };
        title();
        for (int row = 0; row < 2; ++row)
        {
            auto t = r.removeFromTop(kTile);
            r.removeFromTop(8);
            const int w = (t.getWidth() - 4 * 6) / 5;
            for (int i = row * 5; i < juce::jmin(row * 5 + 5, (int) tiles.size()); ++i, t.removeFromLeft(6)) tiles[(size_t) i]->setBounds(t.removeFromLeft(w));
        }
        for (int id : { aim::size, aim::tall, aim::thickness, aim::gap, aim::dot }) slide(id);
        title();
        spread(inks, r.removeFromTop(30), 30);
        r.removeFromTop(8);
        for (int id : { aim::hue, aim::saturation, aim::brightness, aim::opacity }) slide(id);
        title();
        for (int id : { aim::outline, aim::outlineOpacity }) slide(id);
        title();
        for (int id : { aim::outSize, aim::outTall, aim::outThickness, aim::outGap, aim::outOpacity }) slide(id);
        title();
        for (int id : { aim::offsetX, aim::offsetY }) slide(id);
        title();
        flip(aim::adsHide);
        slide(aim::spread);
        for (int id : { aim::spreadFire, aim::spreadMove }) flip(id);
        slide(aim::recover);
    }

private:
    std::function<void(int, float)> onChange;
    std::vector<std::unique_ptr<Tile>> tiles;
    std::vector<std::unique_ptr<Ink>> inks;
    std::map<int, std::unique_ptr<Slide>> slides;
    std::map<int, std::unique_ptr<Switch>> switches;
    std::array<juce::Label, 6> titles;
};

// Ready-made crosshairs, each on a ground where it shows
struct CrossGallery : juce::Component
{
    explicit CrossGallery(std::function<void(const juce::String& name, const aim::Values&)> pick)
    {
        const char* names[] { "Pour gagner", "Pour rire" };
        for (size_t i = 0; i < titles.size(); ++i)
        {
            styleLabel(titles[i], 15.0f, text, true, juce::Justification::centredLeft);
            titles[i].setText(tx(names[i]), juce::dontSendNotification);
            addAndMakeVisible(titles[i]);
        }
        for (auto& r : aim::gallery)
        {
            aim::Values v {};
            aim::readCode(r.code, 1080.0f, v);
            tiles.push_back(std::make_unique<Tile>(tx(r.name), [v, ground = r.ground](juce::Graphics& g, juce::Rectangle<float> box)
            {
                static constexpr juce::uint32 grounds[] { 0xff2b3340, 0xffdfe7ef, 0xffc7a878, 0xff33462f };
                box = box.reduced(6.0f).withTrimmedBottom(-3.0f);
                g.setColour(juce::Colour(grounds[ground]));
                g.fillRoundedRectangle(box, corner(9.0f));
                drawCross(g, v, box.withSizeKeepingCentre(box.getHeight() * 0.8f, box.getHeight() * 0.8f));
            }));
            tiles.back()->onClick = [this, pick, name = tx(r.name), v]
            {
                if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
                pick(name, v);
            };
            addAndMakeVisible(*tiles.back());
        }
        setSize(2 * 14 + kAcross * 84 - 6, 2 * 10 + 2 * 34 + 3 * 96);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(14, 10);
        titles[0].setBounds(r.removeFromTop(34));
        for (size_t i = 0; i < tiles.size(); ++i)
        {
            if (i == kAcross) titles[1].setBounds(r.getX(), r.getY() + 96, r.getWidth(), 34);
            tiles[i]->setBounds(r.getX() + (int) (i % kAcross) * 84, r.getY() + (int) (i / kAcross) * 96 + (i < kAcross ? 0 : 34), 78, 90);
        }
    }

private:
    static constexpr size_t kAcross = 8;
    std::array<juce::Label, 2> titles;
    std::vector<std::unique_ptr<Tile>> tiles;
};

// "Réticule" tab: a crosshair in the middle of the screen, over any game
struct CrossPage : juce::Component, private juce::Timer
{
    using Values = aim::Values;
    using Answer = std::function<void(int, const juce::StringArray&)>;

    explicit CrossPage(vx::Account& a) : account(a)
    {
        juce::PropertiesFile::Options o;  // the file of VX Cross, from when it was an app of its own
        o.applicationName = o.folderName = "VisxeurCross";
        o.filenameSuffix = ".settings";
        o.osxLibrarySubFolder = "Application Support";
        props = std::make_unique<juce::PropertiesFile>(o);
        loadImage(props->getValue("image"));
        custom = fromVar(juce::JSON::parse(props->getValue("custom")));
        const auto saved = juce::JSON::parse(props->getValue("profiles"));  // kept alive: the list below belongs to it
        if (auto* list = saved.getArray())
            for (auto& p : *list)
                if (p["name"].toString().isNotEmpty()) user.push_back({ p["name"].toString(), fromVar(p["values"]) });
        const auto linked = juce::JSON::parse(props->getValue("games"));
        if (auto* g = linked.getDynamicObject())
            for (auto& p : g->getProperties()) games[vv::gameKey(p.name.toString())] = p.value.toString();
        monitorsOff.addLines(props->getValue("monitorsOff"));
        monitorsOff.removeEmptyStrings();
        if (!props->containsKey("monitorsOff"))  // first launch: the main screen only, where games usually run
            for (auto& m : vv::monitors()) if (!m.primary) monitorsOff.add(m.device);

        styleLabel(heading, 26.0f, text, true);
        styleLabel(sub, 13.5f, muted);
        for (auto* b : { &ready, &paste, &screens, &power }) momentary(*b);
        ready.setTooltip(tx("Des réticules tout prêts, un clic pour les prendre"));
        ready.onClick = [this] { openGallery(); };
        paste.setTooltip(tx("Ton réticule Valorant ou CS2, à partir de son code"));
        paste.onClick = [this] { askCode(); };
        screens.setTooltip(tx("Choisir les écrans du réticule"));
        screens.onClick = [this] { screenMenu(); };
        power.onClick = [this] { setActive(!isOn()); };
        cards.onSelect = [this](const juce::String& n) { select(n); };
        cards.onMenu = [this](const juce::String& n) { cardMenu(n); };
        cards.add.onClick = [this] { addMenu(); };
        view.setViewedComponent(&editor, false);
        view.setScrollBarsShown(true, false);
        view.setScrollBarThickness(6);
        scene.set(1);
        styleLabel(tip, 12.5f, muted, false, juce::Justification::centredRight);
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &ready, &paste, &screens, &power, &cards, &picture, &scene, &tip, &view }) addAndMakeVisible(c);
        selected = props->getValue("selected", customName());
        select(names().contains(selected) ? selected : customName());
        showScreens();
        showPower();
        if (props->getBoolValue("shown", false) && !standalone()) setActive(true);
        pace();
    }

    ~CrossPage() override { save(); props->saveIfNeeded(); }

    // ---- What the window uses

    std::function<void(const juce::String& title, const juce::String& message, const juce::StringArray& buttons, Answer done, const std::vector<std::pair<juce::String, juce::String>>& fields)> dialog;
    std::function<void(const juce::String& why, int tier)> onPremium;
    std::function<void()> onGames;  // the page where a game is linked
    std::function<void(const juce::String& from, const juce::String& to)> onRename;

    juce::PropertiesFile& settings() { save(); return *props; }
    bool isOn() const { return display.isOn(); }
    juce::String current() const { return selected; }
    juce::var look() const { return toVar(values); }
    // Game (vv::gameKey) -> its crosshair
    const std::map<juce::String, juce::String>& linked() const { return games; }
    void link(const juce::String& game, const juce::String& name)  // "": none
    {
        if (name.isEmpty()) games.erase(game); else games[game] = name;
        if (name.isNotEmpty() && gameOn == game) select(name);
        save();
        pace();
    }
    juce::Colour colourOf(const juce::String& name) const { return crossColour(valuesOf(name)); }
    static juce::String customName() { return raw("Personnalisé"); }

    void setActive(bool on)
    {
        if (on && standalone())
        {
            say(tx("VX Cross est déjà ouvert"), tx("Le réticule est maintenant dans VX Optic. Quitte l'appli VX Cross (clic droit sur son icône près de l'horloge), sinon tu verrais deux réticules."));
            return;
        }
        if (on) display.apply(shown(), devices());
        else display.off();
        props->setValue("shown", gameOn.isNotEmpty() ? beforeOn : on);  // the PC may be switched off in the middle of a game
        showPower();
        apply();
        pace();
    }

    void showPower()
    {
        power.setButtonText(isOn() ? tx("Cacher le réticule") : tx("Afficher le réticule"));
        power.setToggleState(!isOn(), juce::dontSendNotification);
    }

    void accountChanged() { apply(); cards.refresh(); }

    juce::StringArray names() const
    {
        juce::StringArray list { customName() };
        for (auto& p : aim::presets) list.add(raw(p.name));
        for (auto& [n, v] : user) list.add(n);
        return list;
    }

    void select(const juce::String& name)
    {
        selected = name;
        values = valuesOf(name);
        cards.setNames(names(), selected);
        heading.setText(tx(selected), juce::dontSendNotification);
        sub.setText(findPreset(selected) != nullptr ? tx("Profil intégré · un réglage modifié passe dans « Personnalisé »")
                    : findUser(selected) != nullptr ? tx("Ton profil · les réglages sont enregistrés dedans")
                                                    : tx("Tes réglages · enregistre-les comme profil avec +"), juce::dontSendNotification);
        apply();
        save();
    }

    // A crosshair from elsewhere joins the user's own: nothing they made is replaced. Gives the name it got
    juce::String adopt(const juce::String& wished, const Values& v)
    {
        const auto base = wished.trim().isEmpty() ? tx("Réticule") : wished.trim().substring(0, 40);
        auto name = base;
        if (auto* same = findUser(base); same == nullptr || same->second != v)
        {
            for (int k = 2; names().contains(name); ++k) name = base + " " + juce::String(k);
            user.push_back({ name, v });
        }
        select(name);
        return name;
    }
    juce::String adopt(const juce::String& wished, const juce::var& settings) { return adopt(wished, fromVar(settings)); }

    // How a shared crosshair, or one of ours, looks: over the game, at the size of a forum picture
    static void drawShared(juce::Graphics& g, const juce::var& settings, juce::Rectangle<float> r) { drawCross(g, fromVar(settings), r.withSizeKeepingCentre(r.getHeight() * 0.6f, r.getHeight() * 0.6f)); }
    void drawNamed(juce::Graphics& g, const juce::String& name, juce::Rectangle<float> r) const { drawCross(g, valuesOf(name), r.withSizeKeepingCentre(r.getHeight() * 0.6f, r.getHeight() * 0.6f)); }

    void openGallery()
    {
        juce::CallOutBox::launchAsynchronously(std::make_unique<CrossGallery>([self = juce::Component::SafePointer<CrossPage>(this)](const juce::String& n, const Values& v) { if (self != nullptr) self->adopt(n, v); }),
                                               getParentComponent()->getLocalArea(this, ready.getBounds()), getParentComponent());
    }

    // Valorant, CS2 or ours
    void askCode()
    {
        const auto copied = juce::SystemClipboard::getTextFromClipboard().trim();
        Values v {};
        const bool good = copied.length() < 400 && aim::readCode(copied.toStdString(), height(), v) != nullptr;
        dialog(tx("Coller un code"), tx("Le code de ton réticule Valorant ou CS2 : tu le copies dans les réglages de ton jeu, à la page du viseur. Ceux de VX Optic marchent aussi."),
               { tx("Ajouter"), tx("Annuler") }, [this](int b, const juce::StringArray& t)
        {
            Values got {};
            if (b != 1 || t.size() < 2) return;
            const char* from = aim::readCode(t[0].toStdString(), height(), got);
            if (from == nullptr) { say(tx("Code invalide"), tx("Ce n'est pas un code de réticule Valorant, CS2 ou VX Optic. Copie-le en entier.")); return; }
            adopt(t[1].isNotEmpty() ? t[1] : juce::String(from) == "VX" ? tx("Code collé") : juce::String(from), got);
            if (const int s = (int) got[aim::shape]; !allowed(s)) askFor(s);
        }, { { "Code", good ? copied : juce::String() }, { tx("Nom (si tu veux)"), "" } });
    }

    // The shortcuts it had when it was an app of its own, named as VX Optic's. Once: they are VX Optic's from then on
    std::map<juce::String, juce::String> takeKeys()
    {
        std::map<juce::String, juce::String> keys;
        const auto saved = juce::JSON::parse(props->getValue("hotkeys"));
        if (auto* o = saved.getDynamicObject())
            for (auto& p : o->getProperties())
                keys[p.name.toString() == "toggle" ? juce::String("cross") : "x:" + p.name.toString().substring(2)] = p.value.toString();
        props->removeValue("hotkeys");
        return keys;
    }

    void forget() { picture.forget(); }  // the window is hidden

    // ---- Layout

    void paint(juce::Graphics& g) override { paintCard(g, card.toFloat()); }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(60);
        power.setBounds(head.removeFromRight(196).withSizeKeepingCentre(196, 50));
        screens.setBounds(head.removeFromRight(150).withSizeKeepingCentre(150, 50));
        paste.setBounds(head.removeFromRight(150).withSizeKeepingCentre(150, 50));
        ready.setBounds(head.removeFromRight(110).withSizeKeepingCentre(110, 50));
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head.removeFromTop(22));
        r.removeFromTop(16);
        cards.setBounds(r.removeFromTop(ProfilesPanel::kHeight + 8));
        r.removeFromTop(10);
        card = r.removeFromRight(juce::jlimit(340, 420, r.getWidth() * 2 / 5));
        r.removeFromRight(14);
        auto foot = r.removeFromBottom(46).withTrimmedTop(10);
        scene.setBounds(foot.removeFromLeft(juce::jmin(360, foot.getWidth())));
        tip.setBounds(foot);
        picture.setBounds(r);
        view.setBounds(card.reduced(20, 14).withTrimmedRight(-10));
        editor.setSize(view.getWidth() - 12, CrossEditor::kHeight);
    }

private:
    // ---- Values

    static juce::var toVar(const Values& v)
    {
        auto* o = new juce::DynamicObject();
        for (size_t i = 0; i < v.size(); ++i) o->setProperty(aim::params[i].key, v[i]);
        return o;
    }

    // From a file or the forum (made by anyone): unknown keys ignored, numbers kept in range
    static Values fromVar(const juce::var& o)
    {
        auto v = aim::defaults();
        for (size_t i = 0; i < v.size(); ++i)
            if (o.hasProperty(aim::params[i].key)) v[i] = juce::jlimit(aim::params[i].lo, aim::params[i].hi, (float) o[aim::params[i].key]);
        return v;
    }

    static const aim::Preset* findPreset(const juce::String& name)
    {
        for (auto& p : aim::presets) if (raw(p.name) == name) return &p;
        return nullptr;
    }

    std::pair<juce::String, Values>* findUser(const juce::String& name)
    {
        for (auto& u : user) if (u.first == name) return &u;
        return nullptr;
    }

    Values valuesOf(const juce::String& name) const
    {
        if (auto* p = findPreset(name)) return aim::presetValues(*p);
        for (auto& [n, v] : user) if (n == name) return v;
        return custom;
    }

    // 0: everyone, 1: Booster or Premium, 2: Premium
    bool allowed(int shape) const { return account.opens(aim::shapeTier(shape)); }
    void askFor(int shape)
    {
        onPremium(aim::shapeTier(shape) == 1 ? tx("Les formes Carré et Losange sont réservées aux Boosters et au Premium.") : tx("Ton image comme réticule est réservée au Premium."), aim::shapeTier(shape));
    }

    // What is drawn: a shape this account cannot use (from a code, the forum or a file) shows as the cross
    Values shown() const
    {
        auto v = values;
        if (!allowed((int) std::lround(v[aim::shape]))) v[aim::shape] = 0;
        return v;
    }

    // A slider moved: built-in ones never change, the edit goes to the user's own crosshair or to "Personnalisé"
    void changed(int id, float value)
    {
        if (id == aim::shape)
        {
            const int s = (int) value;
            if (!allowed(s)) { askFor(s); return; }
            if (s == aim::imageShape && (!aim::customImage().isValid() || (int) values[aim::shape] == s)) pickImage();
        }
        values[(size_t) id] = value;
        edited();
    }

    void edited()
    {
        if (auto* u = findUser(selected)) u->second = values;
        else
        {
            custom = values;
            if (selected != customName()) { select(customName()); return; }
        }
        apply();
        save();
    }

    void apply()
    {
        const auto v = shown();
        picture.show(v);
        editor.show(v, [this](int s) { return allowed(s); });
        for (auto& row : cards.rows) if (row->getToggleState()) row->repaint();
        const bool moves = v[aim::spread] > 0 || v[aim::adsHide] > 0.5f;
        tip.setText(moves ? tx("Clique dans l'image pour tirer") : juce::String(), juce::dontSendNotification);
        if (isOn()) display.apply(v, devices());
        // The 60 Hz watch on the mouse and ZQSD runs only while it has something to do
        if (isOn() && moves) { if (!fast.isTimerRunning()) fast.startTimerHz(60); }
        else { fast.stopTimer(); open = 0; display.dynamic(0, false); }
    }

    // 60 Hz while it moves: hide while aiming (right button), open the arms on fire or movement, close them at the chosen speed
    void tick()
    {
        const auto& v = values;
        bool opens = v[aim::spreadFire] > 0.5f && vv::keyHeld(0x01);
        if (v[aim::spreadMove] > 0.5f)
            for (int k : { 'Z', 'Q', 'S', 'D', 'W', 'A' }) opens = opens || vv::keyHeld(k);  // AZERTY and QWERTY
        open = opens ? std::min(1.0f, open + 0.25f) : std::max(0.0f, open - v[aim::recover] * 0.012f);
        display.dynamic((int) std::lround(v[aim::spread] * open), v[aim::adsHide] > 0.5f && vv::keyHeld(0x02));
    }

    void save()
    {
        props->setValue("custom", juce::JSON::toString(toVar(custom), true));
        juce::Array<juce::var> list;
        for (auto& [n, v] : user)
        {
            auto* o = new juce::DynamicObject();
            o->setProperty("name", n);
            o->setProperty("values", toVar(v));
            list.add(o);
        }
        props->setValue("profiles", juce::JSON::toString(juce::var(list), true));
        props->setValue("selected", gameOn.isNotEmpty() ? beforeGame : selected);
        props->setValue("monitorsOff", monitorsOff.joinIntoString("\n"));
        auto* g = new juce::DynamicObject();
        for (auto& [exe, p] : games) g->setProperty(exe, p);
        props->setValue("games", juce::JSON::toString(juce::var(g), true));
    }

    // ---- Menus

    void say(const juce::String& title, const juce::String& line) { dialog(title, line, { "OK" }, {}, {}); }

    void addMenu()
    {
        juce::PopupMenu m;
        m.addItem(1, tx("Nouveau réticule avec les réglages actuels"));
        m.addItem(3, tx("Coller un code…"));
        m.addItem(2, tx("Importer un réticule…"));
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&cards.add).withStandardItemHeight(32), [this](int r)
        {
            if (r == 2) importFile();
            if (r == 3) askCode();
            if (r != 1) return;
            dialog(tx("Nouveau réticule"), {}, { tx("Créer"), tx("Annuler") }, [this](int b, const juce::StringArray& t)
            {
                if (b == 1 && !t.isEmpty() && t[0].isNotEmpty()) adopt(t[0], values);
            }, { { tx("Nom"), "" } });
        });
    }

    void cardMenu(const juce::String& name)
    {
        juce::PopupMenu m;
        m.addItem(7, tx("Copier le lien, avec l'image"));
        m.addItem(5, tx("Copier le code"));
        m.addItem(1, tx("Exporter…"));
        m.addItem(6, tx("Renommer…"), findUser(name) != nullptr);
        m.addItem(2, tx("Supprimer"), findUser(name) != nullptr);
        m.addSeparator();
        m.addItem(3, tx("Lier à un jeu…  (Premium)"));
        m.showMenuAsync(juce::PopupMenu::Options().withStandardItemHeight(32), [this, name](int r)
        {
            if (r == 1) exportFile(name);
            if (r == 3) onGames();
            if (r == 6) rename(name);
            if (r == 5)
            {
                juce::SystemClipboard::copyTextToClipboard(aim::toCode(valuesOf(name)));
                say(tx("Code copié"), tx("Envoie-le à tes amis : ils cliquent sur « Coller un code » et ils ont ton réticule. L'image perso n'est pas dans le code."));
            }
            if (r == 7)
            {
                juce::SystemClipboard::copyTextToClipboard(juce::String(vx::Account::site) + "/visxeur/" + tx("reticule") + "?c=" + aim::toCode(valuesOf(name)));
                say(tx("Lien copié"), tx("Colle-le sur Discord : l'image de ton réticule s'affiche. Tes amis le reprennent pour Valorant, CS2 ou VX Optic, sans rien installer."));
            }
            if (r != 2) return;
            dialog(tx("Supprimer le réticule ?"), tx("« ") + name + tx(" » sera supprimé de cet ordinateur."), { tx("Supprimer"), tx("Annuler") }, [this, name](int b, const juce::StringArray&)
            {
                if (b != 1) return;
                user.erase(std::remove_if(user.begin(), user.end(), [&](auto& u) { return u.first == name; }), user.end());
                select(selected == name ? customName() : selected);
            }, {});
        });
    }

    void rename(const juce::String& name)
    {
        dialog(tx("Renommer"), {}, { tx("Renommer"), tx("Annuler") }, [this, name](int r, const juce::StringArray& t)
        {
            auto* u = findUser(name);
            const auto to = t.isEmpty() ? juce::String() : t[0].trim().substring(0, 40);
            if (r != 1 || u == nullptr || to.isEmpty() || to == name) return;
            if (names().contains(to)) { say(tx("Renommer"), tx("Un réticule porte déjà ce nom.")); return; }
            u->first = to;
            for (auto& g : games) if (g.second == name) g.second = to;
            if (beforeGame == name) beforeGame = to;
            onRename(name, to);
            select(selected == name ? to : selected);
        }, { { tx("Nom"), name } });
    }

    void exportFile(const juce::String& name)
    {
        chooser = std::make_unique<juce::FileChooser>(tx("Exporter le réticule"),
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(juce::File::createLegalFileName(name) + ".vxcross"), "*.vxcross");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this, name](const juce::FileChooser& fc)
        {
            if (fc.getResult() == juce::File()) return;
            auto* o = new juce::DynamicObject();
            o->setProperty("app", "VX Cross");
            o->setProperty("nom", name);
            o->setProperty("reglages", toVar(valuesOf(name)));
            if (!fc.getResult().replaceWithText(juce::JSON::toString(juce::var(o)))) say(tx("Export impossible"), tx("Le fichier n'a pas pu être écrit à cet endroit."));
        });
    }

    void importFile()
    {
        chooser = std::make_unique<juce::FileChooser>(tx("Importer un réticule"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.vxcross;*.json");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            const auto json = file.getSize() < 100000 ? juce::JSON::parse(file.loadFileAsString()) : juce::var();
            if (!json.hasProperty("reglages")) { say(tx("Profil illisible"), tx("Ce fichier n'est pas un réticule VX Optic.")); return; }
            adopt(json["nom"].toString().trim().isNotEmpty() ? json["nom"].toString() : file.getFileNameWithoutExtension(), json["reglages"]);
        });
    }

    // Shape "Image" (Premium): a PNG or JPG from the computer, kept small; one picture for every crosshair
    void pickImage()
    {
        chooser = std::make_unique<juce::FileChooser>(tx("Choisis l'image du réticule"), juce::File::getSpecialLocation(juce::File::userPicturesDirectory), "*.png;*.jpg;*.jpeg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            if (!loadImage(file)) { say(tx("Image illisible"), tx("Choisis une image PNG ou JPG de moins de 4 Mo.")); return; }
            props->setValue("image", file.getFullPathName());
            apply();
        });
    }

    static bool loadImage(const juce::File& file)
    {
        if (!file.existsAsFile() || file.getSize() > 4 * 1024 * 1024) return false;
        auto img = juce::ImageFileFormat::loadFrom(file);
        if (!img.isValid()) return false;
        if (const int most = juce::jmax(img.getWidth(), img.getHeight()); most > 256)  // a crosshair never needs more
            img = img.rescaled(juce::jmax(1, img.getWidth() * 256 / most), juce::jmax(1, img.getHeight() * 256 / most), juce::Graphics::highResamplingQuality);
        aim::customImage() = juce::SoftwareImageType().convert(img.convertedToFormat(juce::Image::ARGB));
        return true;
    }

    // ---- Screens and games

    juce::StringArray devices() const
    {
        juce::StringArray list;
        for (auto& m : vv::monitors()) if (!monitorsOff.contains(m.device)) list.add(m.device);
        return list;
    }
    float height() const
    {
        for (auto& m : vv::monitors()) if (!monitorsOff.contains(m.device)) return (float) m.height;
        return 1080.0f;
    }

    void showScreens()
    {
        const int all = (int) vv::monitors().size(), on = devices().size();
        screens.setButtonText(on == all ? (all > 1 ? tx("Tous les écrans") : tx("Mon écran")) : juce::String(on) + tx(" écran sur ") + juce::String(all));
    }

    void screenMenu()
    {
        auto panel = std::make_unique<ScreensPanel>(
            [this](const juce::String& d) { return !monitorsOff.contains(d); },
            [this](const juce::String& d)
            {
                if (monitorsOff.contains(d)) monitorsOff.removeString(d);
                else if (devices().size() > 1) monitorsOff.add(d);  // never no screen at all
                showScreens();
                apply();
                save();
            },
            [] { return false; });
        panel->title.setText(tx("Où afficher le réticule ?"), juce::dontSendNotification);
        juce::CallOutBox::launchAsynchronously(std::move(panel), getParentComponent()->getLocalArea(this, screens.getBounds()), getParentComponent());
    }

    // VX Cross, the app it was: both at once would draw two crosshairs and write the same settings file
    static bool standalone()
    {
        const auto all = vv::runningPrograms();
        return std::any_of(all.begin(), all.end(), [](auto& p) { return p.startsWith("vxcross") || p.startsWith("vx cross"); });
    }

    // Awake only while there is something to look after
    void pace() { if (isOn() || !games.empty() || gameOn.isNotEmpty()) startTimer(2000); else stopTimer(); }

    // Every 2 s: back on top of the game, and a linked game started or stopped?
    void timerCallback() override
    {
        if (isOn()) display.keep();
        if ((games.empty() || !account.premium()) && gameOn.isEmpty()) return;
        const auto running = vv::runningGames();
        juce::String found;
        if (account.premium()) for (auto& [exe, p] : games) if (running.contains(exe) && names().contains(p)) { found = exe; break; }
        if (found == gameOn) return;
        if (gameOn.isEmpty()) { beforeGame = selected; beforeOn = isOn(); }
        gameOn = found;
        select(found.isNotEmpty() ? games[found] : names().contains(beforeGame) ? beforeGame : customName());
        setActive(found.isNotEmpty() || beforeOn);
    }

    vx::Account& account;
    std::unique_ptr<juce::PropertiesFile> props;
    aim::Display display;
    Values values = aim::defaults(), custom = aim::defaults();  // custom: "Personnalisé"
    std::vector<std::pair<juce::String, Values>> user;          // made with "+", pasted, imported or from the forum
    juce::String selected;
    juce::StringArray monitorsOff;                 // device names of the screens left out
    std::map<juce::String, juce::String> games;    // game (vv::gameKey) -> crosshair, Premium
    juce::String gameOn, beforeGame;               // the game whose crosshair is on, and the one it replaced
    bool beforeOn = false;
    float open = 0.0f;                             // the arms on the screen, 0: closed, 1: fully open
    juce::TimedCallback fast { [this] { tick(); } };

    juce::Label heading, sub, tip;
    Pill ready { tx("Galerie") }, paste { tx("Coller un code") }, screens { "" }, power { "", Pill::Look::grad };
    ProfilesPanel cards { { [this](juce::Graphics& g, const juce::String& n, juce::Rectangle<float> box, juce::Colour c) { drawCross(g, n == selected ? values : valuesOf(n), box, c); },
                            [this](const juce::String& n) { return n == selected ? cyan : crossColour(valuesOf(n)); },
                            [](const juce::String&) { return false; } }, tx("Nouveau réticule, ou coller un code") };
    CrossView picture;
    Choice scene { tx("Décor"), { tx("Nuit"), tx("Plein jour"), "Tunnel" }, [this](int i) { scene.set(i); picture.pick(i); } };
    CrossEditor editor { [this](int id, float v) { changed(id, v); }, [this](juce::Colour c) { aim::setColour(values, c.getRed(), c.getGreen(), c.getBlue()); aim::keepInRange(values); edited(); } };
    Scroller view;
    juce::Rectangle<int> card;
    std::unique_ptr<juce::FileChooser> chooser;
};
}
