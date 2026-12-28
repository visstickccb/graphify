#pragma once
#include "BinaryData.h"
#include "Cards.h"
#include "ClipEditor.h"
#include "MousePage.h"
#include "Pointer.h"

namespace vv
{
// What Windows' settings hold for a role: "type:path", empty when there is nothing
juce::String systemPointer(const juce::String& role);
bool setSystemPointer(const juce::String& role, const juce::String& value);
bool reloadPointers();
juce::String pointerSelfTest();

struct PointerLook
{
    enum Shape { target, ring, dot, cross, arrow, diamond, star, bolt };
    static constexpr int kShapes = 8;
    static int tier(int shape) { return shape == star ? 1 : shape == bolt ? 2 : 0; }  // who gets it, as in Account::opens
    int shape = target, size = 17, line = 10, edge = 0;  // size: pixels, on a pointer 32 wide. line: % of the size
    juce::Colour colour { juce::Colours::white };
    bool links = true;  // over links too, where Windows shows a hand

    juce::String toString() const
    {
        return juce::StringArray { juce::String(shape), juce::String(size), juce::String(line), juce::String(edge), colour.toString(), links ? "1" : "0" }.joinIntoString(" ");
    }
    static PointerLook from(const juce::String& s)
    {
        const auto t = juce::StringArray::fromTokens(s, " ", "");
        PointerLook p;
        if (t.size() != 6) return p;
        p.shape = juce::jlimit(0, kShapes - 1, t[0].getIntValue());
        p.size = juce::jlimit(6, 30, t[1].getIntValue());
        p.line = juce::jlimit(4, 40, t[2].getIntValue());
        p.edge = juce::jlimit(0, 3, t[3].getIntValue());
        p.colour = juce::Colour::fromString(t[4]).withAlpha(1.0f);
        p.links = t[5] == "1";
        return p;
    }

    float hot() const { return shape == arrow ? 0.0625f : 0.5f; }  // the arrow clicks with its tip, the others with their middle

    // In a square of that side
    void draw(juce::Graphics& g, juce::Rectangle<float> square) const
    {
        const float s = square.getWidth(), rim = s * (float) edge / 32.0f, pen = juce::jmax(s / 32.0f, s * (float) (size * line) / 3200.0f);
        const float d = juce::jmin(s * (float) size / 32.0f, s - 2.0f * rim - pen);  // never cut by the edge of the square
        const auto c = square.getPosition() + juce::Point<float>(s, s) * hot();
        auto round = [&](float w) { juce::Path p; p.addEllipse(juce::Rectangle<float>(w, w).withCentre(c)); return p; };
        juce::Path all;
        auto stroked = [&](const juce::Path& p) { juce::Path q; juce::PathStrokeType(pen).createStrokedPath(q, p, {}, 8.0f); all.addPath(q); };
        switch (shape)
        {
            case target: stroked(round(d)); all.addPath(round(d * 0.36f)); break;
            case ring: stroked(round(d)); break;
            case dot: all = round(d); break;
            case cross:
                for (int i = 0; i < 4; ++i)
                {
                    const auto way = juce::Point<float>(i == 0 ? 1.0f : i == 1 ? -1.0f : 0.0f, i == 2 ? 1.0f : i == 3 ? -1.0f : 0.0f);
                    juce::Path p;
                    p.addLineSegment({ c + way * d * 0.16f, c + way * d * 0.5f }, pen);
                    all.addPath(p);
                }
                break;
            case arrow:
                all.startNewSubPath(c);
                for (auto [x, y] : { std::pair { 0.0f, 1.0f }, { 0.235f, 0.785f }, { 0.4f, 1.13f }, { 0.56f, 1.05f }, { 0.4f, 0.715f }, { 0.71f, 0.69f } }) all.lineTo(c + juce::Point<float>(x, y) * d * 0.8f);
                all.closeSubPath();
                break;
            case star: all.addStar(c.translated(0, d * 0.03f), 5, d * 0.25f, d * 0.56f); break;
            case bolt:
                all.startNewSubPath(c + juce::Point<float>(0.13f, -0.56f) * d);
                for (auto [x, y] : { std::pair { -0.36f, 0.1f }, { -0.05f, 0.1f }, { -0.13f, 0.56f }, { 0.36f, -0.12f }, { 0.05f, -0.12f } }) all.lineTo(c + juce::Point<float>(x, y) * d);
                all.closeSubPath();
                break;
            default:
                all.startNewSubPath(c.translated(0, -d * 0.5f));
                all.lineTo(c.translated(d * 0.5f, 0));
                all.lineTo(c.translated(0, d * 0.5f));
                all.lineTo(c.translated(-d * 0.5f, 0));
                all.closeSubPath();
        }
        if (rim > 0)
        {
            g.setColour(colour.getPerceivedBrightness() < 0.25f ? juce::Colours::white : juce::Colours::black);
            g.strokePath(all, juce::PathStrokeType(rim * 2.0f, juce::PathStrokeType::curved));
        }
        g.setColour(colour);
        g.fillPath(all);
    }

    juce::Image picture(int side) const
    {
        juce::Image img(juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
        juce::Graphics g(img);
        draw(g, img.getBounds().toFloat());
        return img;
    }

    // Every size Windows asks for, from a screen at 100 % to one at 300 %
    std::string file() const
    {
        std::vector<CursorPicture> all;
        for (int side : { 32, 40, 48, 56, 64, 72, 96 })
        {
            const auto img = picture(side);
            CursorPicture p { side, {} };
            for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) p.argb.push_back(img.getPixelAt(x, y).getARGB());
            all.push_back(std::move(p));
        }
        return cursorFile(all, hot());
    }
};
}

namespace ui
{
// "Curseur" tab: the pointer of the whole of Windows. Windows draws it, so nothing of ours runs
struct PointerPage : juce::Component, private juce::Timer
{
    explicit PointerPage(juce::PropertiesFile& p) : mouse(p), props(p), look(vv::PointerLook::from(p.getValue("pointerLook")))
    {
        styleLabel(heading, 26.0f, text, true);
        heading.setText(tx("Curseur"), juce::dontSendNotification);
        styleLabel(sub, 13.5f, muted);
        styleLabel(note, 12.5f, muted, false, juce::Justification::topLeft);
        note.setMinimumHorizontalScale(1.0f);
        momentary(put);
        put.onClick = [this] { said = place(!placed()) ? juce::String() : tx("Windows a refusé ce curseur."); show(); };
        static constexpr const char* names[] { "Anneau et point", "Anneau", "Point", "Croix", "Flèche", "Losange", "Étoile", "Éclair" };
        for (int i = 0; i < vv::PointerLook::kShapes; ++i)
        {
            shapes.push_back(std::make_unique<Tile>(tx(names[i]), [this, i](auto& g, auto r) { drawShape(g, r, i); }));
            shapes.back()->onClick = [this, i] { if (shapes[(size_t) i]->locked) { onLocked(i); return; } look.shape = i; changed(); };
            shapes.back()->tier = vv::PointerLook::tier(i);
            addAndMakeVisible(*shapes.back());
        }
        for (auto c : { 0xffffffff, 0xff7fd0ff, 0xff3fe0a5, 0xffd7ff3e, 0xffffc857, 0xffff7f3f, 0xffff4d5e, 0xffff7ad9, 0xffa78bff, 0xff14161a })
        {
            inks.push_back(std::make_unique<Ink>(juce::Colour((juce::uint32) c)));
            inks.back()->onClick = [this, k = inks.back()->colour] { look.colour = k; changed(); };
            addAndMakeVisible(*inks.back());
        }
        const std::tuple<Slide*, int, int, int, const char*> slides[] { { &size, 6, 30, 17, " px" }, { &line, 4, 40, 10, " %" }, { &edge, 0, 3, 0, " px" }, { &hue, 0, 360, 200, "" } };
        for (auto& [s, lo, hi, def, unit] : slides)
        {
            s->slider.setRange(lo, hi, 1.0);
            s->slider.setDoubleClickReturnValue(true, def);
            s->slider.setTextValueSuffix(unit);
            addAndMakeVisible(*s);
        }
        hue.slider.setTextValueSuffix(tx("°"));
        hue.slider.getProperties().set("id", vv::hue);  // its track shows the colours
        hue.slider.setDoubleClickReturnValue(false, 0);
        size.slider.onValueChange = [this] { look.size = (int) size.slider.getValue(); changed(); };
        line.slider.onValueChange = [this] { look.line = (int) line.slider.getValue(); changed(); };
        edge.slider.onValueChange = [this] { look.edge = (int) edge.slider.getValue(); changed(); };
        hue.slider.onValueChange = [this] { look.colour = juce::Colour::fromHSV((float) hue.slider.getValue() / 360.0f, 0.85f, 1.0f, 1.0f); changed(); };
        links.detail = tx("Sinon Windows garde sa main dessus");
        links.onClick = [this] { look.links = links.getToggleState(); changed(); };
        for (auto* c : std::initializer_list<juce::Component*> { &heading, &sub, &put, &tryIt, &links, &note, &side }) addAndMakeVisible(c);
        addChildComponent(mouse);
        turn(0);
        show();
    }

    // Its look, or the mouse itself
    void turn(int which)
    {
        side.set(which);
        mouse.setVisible(which == 1);
        for (auto* c : std::initializer_list<juce::Component*> { &put, &tryIt, &links, &note, &hue, &size, &line, &edge }) c->setVisible(which == 0);
        for (auto& s : shapes) s->setVisible(which == 0);
        for (auto& i : inks) i->setVisible(which == 0);
        sub.setText(which == 0 ? tx("Ta souris à ta façon, partout dans Windows. Rien ne tourne : zéro FPS perdu.") : tx("Le DPI, la fréquence et la batterie de ta souris, sans le logiciel de la marque."), juce::dontSendNotification);
        if (which == 1) mouse.refresh();
        repaint();
    }
    MousePage mouse;

    std::function<void(int shape)> onLocked;
    // opens: does this account get that tier? sure: the site said so. Then a shape of a grade that has ended leaves the mouse
    void allow(const std::function<bool(int tier)>& opens, bool sure)
    {
        for (int i = 0; i < vv::PointerLook::kShapes; ++i) { shapes[(size_t) i]->locked = !opens(vv::PointerLook::tier(i)); shapes[(size_t) i]->repaint(); }
        if (sure && shapes[(size_t) look.shape]->locked) { look.shape = vv::PointerLook::target; changed(); }
    }

    juce::File file() const { return props.getFile().getSiblingFile("curseur.cur"); }
    juce::String ours() const { return "1:" + file().getFullPathName(); }
    bool placed() const { return vv::systemPointer("Arrow") == ours(); }

    // Puts this pointer, or gives back the one there was. That one is written down before anything changes, and only it comes back:
    // a pointer picked since in Windows' own settings is left alone
    bool place(bool on)
    {
        if (on)
        {
            const auto bytes = look.file();
            file().getParentDirectory().createDirectory();
            if (!file().replaceWithData(bytes.data(), bytes.size())) return false;
        }
        bool ok = true;
        for (const juce::String role : { "Arrow", "Hand" })
        {
            const auto key = "pointerBefore" + role, now = vv::systemPointer(role);
            if (on && (role == "Arrow" || look.links))
            {
                if (now == ours()) continue;
                props.setValue(key, now);
                props.saveIfNeeded();
                ok = vv::setSystemPointer(role, ours()) && ok;
            }
            else if (now == ours()) ok = vv::setSystemPointer(role, props.getValue(key)) && ok;
        }
        return vv::reloadPointers() && ok;
    }

    void refresh() { said.clear(); show(); if (mouse.isVisible()) mouse.refresh(); }

    void paint(juce::Graphics& g) override { if (!mouse.isVisible()) for (auto& r : { left, right }) paintCard(g, r.toFloat()); }

    void resized() override
    {
        auto r = getLocalBounds();
        auto head = r.removeFromTop(60);
        side.setBounds(head.removeFromRight(284).withSizeKeepingCentre(284, 38));  // 74 of them for a title it does not have
        put.setBounds(head.removeFromRight(230).withSizeKeepingCentre(230, 50));
        heading.setBounds(head.removeFromTop(36));
        sub.setBounds(head.removeFromTop(22));
        r.removeFromTop(16);
        mouse.setBounds(r);
        right = r.removeFromRight(juce::jlimit(380, 460, r.getWidth() * 2 / 5));
        r.removeFromRight(14);
        left = r;
        tryIt.setBounds(left.reduced(14));

        auto c = right.reduced(22, 18);
        const int gap = c.getHeight() > 480 ? 16 : 8, tile = juce::jmin(96, (c.getHeight() - 6 * gap - 4 * 40 - 30 - 42 - 36) / 2);
        for (int row = 0; row < 2; ++row)
        {
            auto t = c.removeFromTop(tile);
            c.removeFromTop(8);
            const int w = (t.getWidth() - 24) / 4;
            for (int i = 0; i < 4; ++i, t.removeFromLeft(8)) shapes[(size_t) (row * 4 + i)]->setBounds(t.removeFromLeft(w));
        }
        c.removeFromTop(gap - 8 + 4);
        spread(inks, c.removeFromTop(30), 30);
        c.removeFromTop(gap);
        for (auto* s : { &hue, &size, &line, &edge }) s->setBounds(c.removeFromTop(40));
        c.removeFromTop(gap);
        links.setBounds(c.removeFromTop(42).withTrimmedLeft(5));
        c.removeFromTop(gap);
        note.setBounds(c.withHeight(juce::jmin(54, c.getHeight())));
    }

private:
    friend juce::String vv::pointerSelfTest();

    void drawShape(juce::Graphics& g, juce::Rectangle<float> r, int shape) const
    {
        auto l = look;
        l.shape = shape;
        l.size = shape == vv::PointerLook::arrow ? 17 : shape == vv::PointerLook::dot ? 12 : 20;
        const float s = juce::jmin(r.getWidth(), r.getHeight()) * 1.35f;  // the pointer takes the middle of its square only
        auto box = juce::Rectangle<float>(s, s).withCentre(r.getCentre());
        if (shape == vv::PointerLook::arrow) box.translate(s * 0.26f, s * 0.14f);
        l.draw(g, box);
    }

    // Moves with the mouse as the real one would, over a light page, a dark one and a game; drawn large underneath
    struct Try : juce::Component
    {
        explicit Try(PointerPage& p) : page(p) {}
        void visibilityChanged() override { if (!isVisible()) game = {}; }
        void resized() override { game = {}; }
        void paint(juce::Graphics& g) override
        {
            auto r = getLocalBounds();
            auto low = r.removeFromBottom(r.getHeight() * 2 / 5);
            juce::Path round;
            round.addRoundedRectangle(getLocalBounds().toFloat(), corner(14.0f));
            g.reduceClipRegion(round);
            if (game.isNull())
            {
                game = juce::Image(juce::Image::RGB, juce::jmax(1, r.getWidth()), juce::jmax(1, r.getHeight()), true, juce::SoftwareImageType());
                juce::Graphics p(game);
                p.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                p.drawImage(juce::ImageFileFormat::loadFrom(BinaryData::rust_jour_jpg, (size_t) BinaryData::rust_jour_jpgSize), game.getBounds().toFloat(), juce::RectanglePlacement::fillDestination);
            }
            g.drawImageAt(game, r.getX(), r.getY());
            const auto big = r.toFloat();
            const float s = juce::jmin(big.getHeight(), big.getWidth()) * 1.2f;
            auto box = juce::Rectangle<float>(s, s).withCentre(big.getCentre());
            if (page.look.shape == vv::PointerLook::arrow) box.translate(s * 0.27f, s * 0.12f);
            page.look.draw(g, box);
            const juce::Colour grounds[] { juce::Colour(0xfff4f5f7), juce::Colour(0xff16181d) };
            for (int i = 0; i < 2; ++i)
            {
                auto half = i == 0 ? low.removeFromLeft(low.getWidth() / 2) : low;
                g.setColour(grounds[i]);
                g.fillRect(half);
                page.look.draw(g, juce::Rectangle<float>(32.0f, 32.0f).withCentre(half.toFloat().getCentre()));
                g.setColour(grounds[1 - i].withAlpha(0.6f));
                g.setFont(font(12.5f));
                g.drawText(i == 0 ? tx("Taille réelle, sur du clair") : tx("Et sur du foncé"), half.removeFromBottom(30), juce::Justification::centredTop, false);
            }
            const auto tag = r.removeFromBottom(40).toFloat().withSizeKeepingCentre(300.0f, 28.0f);
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillRoundedRectangle(tag, 14.0f);
            g.setColour(juce::Colours::white);
            g.setFont(font(12.5f, true));
            g.drawText(tx("Passe ta souris ici pour l'essayer"), tag, juce::Justification::centred, false);
        }
        PointerPage& page;
        juce::Image game;
    };

    void changed()
    {
        props.setValue("pointerLook", look.toString());
        show();
        startTimer(250);
    }

    // The slider has stopped: the pointer already in place follows
    void timerCallback() override
    {
        stopTimer();
        if (placed() && !place(true)) { said = tx("Windows a refusé ce curseur."); show(); }
    }

    void show()
    {
        size.slider.setValue(look.size, juce::dontSendNotification);
        line.slider.setValue(look.line, juce::dontSendNotification);
        edge.slider.setValue(look.edge, juce::dontSendNotification);
        if (look.colour.getSaturation() > 0.05f) hue.slider.setValue(juce::roundToInt(look.colour.getHue() * 360.0f), juce::dontSendNotification);
        links.setToggleState(look.links, juce::dontSendNotification);
        for (int i = 0; i < (int) shapes.size(); ++i) shapes[(size_t) i]->setToggleState(i == look.shape, juce::dontSendNotification);
        for (auto& i : inks) i->setToggleState(i->colour == look.colour, juce::dontSendNotification);
        const bool stroked = look.shape <= vv::PointerLook::ring || look.shape == vv::PointerLook::cross;
        line.setEnabled(stroked);
        line.setAlpha(stroked ? 1.0f : 0.35f);
        const bool there = placed();
        put.setButtonText(there ? tx("Remettre celui d'avant") : tx("Mettre ce curseur"));
        put.setToggleState(!there, juce::dontSendNotification);
        note.setColour(juce::Label::textColourId, said.isNotEmpty() ? hot : muted);
        note.setText(said.isNotEmpty() ? said : there ? tx("En place, et il reste après un redémarrage. Un jeu qui dessine son propre curseur garde le sien.")
                                                      : tx("Un jeu qui dessine son propre curseur garde le sien."), juce::dontSendNotification);
        tryIt.setMouseCursor(juce::MouseCursor(juce::ScaledImage(look.picture(64), 2.0), juce::Point<int>(1, 1) * juce::roundToInt(look.hot() * 32.0f)));
        repaint();
    }

    juce::PropertiesFile& props;
    vv::PointerLook look;
    juce::String said;  // what went wrong
    juce::Label heading, sub, note;
    Pill put { "", Pill::Look::grad };
    std::vector<std::unique_ptr<Tile>> shapes;
    std::vector<std::unique_ptr<Ink>> inks;
    Slide hue { tx("Teinte") }, size { tx("Taille") }, line { tx("Épaisseur") }, edge { tx("Contour") };
    Switch links { tx("Aussi sur les liens") };
    Try tryIt { *this };
    Choice side { {}, { tx("Curseur"), tx("Souris") }, [this](int i) { turn(i); } };
    juce::Rectangle<int> left, right;
};
}
