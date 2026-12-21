#pragma once
#include "Theme.h"
#include "Filter.h"

// The big before / after picture: three drawn scenes, then the user's own screenshots
namespace ui
{
// Every pixel through the filter, in one pass with tables (about 1 ms for a full HD wide preview)
inline juce::Image filtered(const juce::Image& source, const vv::Values& v)
{
    const vv::Table t(vv::matrix(v), vv::ramp(v));
    auto out = source.createCopy();
    juce::Image::BitmapData bd(out, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < bd.height; ++y)
        for (int x = 0; x < bd.width; ++x)
        {
            auto* p = (juce::PixelRGB*) bd.getPixelPointer(x, y);
            const int r = p->getRed(), g = p->getGreen(), b = p->getBlue();
            p->setARGB(255, t(0, r, g, b), t(1, r, g, b), t(2, r, g, b));
        }
    return out;
}

inline juce::Path hills(float w, float h, float base, float high, float k, float phase)
{
    juce::Path p;
    p.startNewSubPath(0, h);
    for (float x = 0; x <= w; x += 4.0f)
        p.lineTo(x, base - high * (0.5f + 0.32f * std::sin(x * k + phase) + 0.18f * std::sin(x * k * 2.7f + phase * 3.0f)));
    p.lineTo(w, h);
    p.closeSubPath();
    return p;
}

inline void soldier(juce::Graphics& g, float x, float foot, float s, juce::Colour body, juce::Colour skin)
{
    g.setColour(body);
    g.fillRoundedRectangle(x - 7 * s, foot - 40 * s, 14 * s, 22 * s, 4 * s);
    g.fillRect(x - 6 * s, foot - 20 * s, 5 * s, 20 * s);
    g.fillRect(x + 1 * s, foot - 20 * s, 5 * s, 20 * s);
    g.fillRect(x - 3 * s, foot - 36 * s, 24 * s, 3 * s);  // rifle
    g.setColour(skin);
    g.fillEllipse(x - 5 * s, foot - 51 * s, 10 * s, 11 * s);
}

inline juce::Image drawScene(int which)
{
    using C = juce::Colour;
    constexpr float w = 960, h = 540;
    juce::Image img(juce::Image::RGB, (int) w, (int) h, true);
    juce::Graphics g(img);
    juce::Random rnd(7 + which);
    auto down = [&](C a, C b, float y0, float y1) { g.setGradientFill(juce::ColourGradient(a, 0, y0, b, 0, y1, false)); };
    auto halo = [&](C c, float x, float y, float r) { g.setGradientFill(juce::ColourGradient(c, x, y, c.withAlpha(0.0f), x + r, y, true)); g.fillEllipse(x - r, y - r, 2 * r, 2 * r); };
    auto pine = [&](float x, float foot, float s, C c)
    {
        g.setColour(c);
        for (int k = 0; k < 4; ++k)
        {
            juce::Path t;
            const float y = foot - s * (0.12f + 0.2f * (float) k), half = s * (0.24f - 0.05f * (float) k);
            t.addTriangle(x - half, y, x + half, y, x, y - s * 0.34f);
            g.fillPath(t);
        }
        g.fillRect(x - s * 0.02f, foot - s * 0.14f, s * 0.04f, s * 0.16f);
    };
    if (which == 0)  // night: two players hidden in the dark, what "Rust nuit" is for
    {
        down(C(0xff050a18), C(0xff14233c), 0, 330); g.fillAll();
        for (int i = 0; i < 90; ++i) { g.setColour(juce::Colours::white.withAlpha(0.15f + 0.5f * rnd.nextFloat())); const float d = 1.0f + rnd.nextFloat() * 1.4f; g.fillEllipse(rnd.nextFloat() * w, rnd.nextFloat() * 260, d, d); }
        halo(C(0x505c7fb0), 730, 100, 190);
        g.setColour(C(0xffd9dfd0)); g.fillEllipse(705, 75, 50, 50);
        g.setColour(C(0xff0d182b)); g.fillPath(hills(w, h, 350, 120, 0.008f, 1));
        g.setColour(C(0xff091222)); g.fillPath(hills(w, h, 385, 80, 0.013f, 4));
        for (int i = 0; i < 26; ++i) pine((float) i * 39 + rnd.nextFloat() * 20, 395 + rnd.nextFloat() * 14, 70 + rnd.nextFloat() * 70, C(0xff060d18));
        down(C(0xff0c1518), C(0xff05090b), 380, h); g.fillPath(hills(w, h, 410, 30, 0.006f, 2));
        g.setColour(C(0xff10171c)); g.fillRect(560, 330, 170, 100);
        juce::Path roof; roof.addTriangle(540, 334, 750, 334, 645, 276); g.setColour(C(0xff0b1014)); g.fillPath(roof);
        halo(C(0x60ff9a3c), 612, 378, 110);
        g.setColour(C(0xffffb45a)); g.fillRect(594, 360, 36, 36);
        g.setColour(C(0xff3a2410)); g.fillRect(610, 360, 3, 36); g.fillRect(594, 376, 36, 3);
        soldier(g, 250, 470, 1.9f, C(0xff141d1c), C(0xff241d18));
        soldier(g, 430, 440, 1.2f, C(0xff121a1a), C(0xff201a16));
        for (int i = 0; i < 200; ++i) { const float x = rnd.nextFloat() * w, y = 440 + rnd.nextFloat() * 100; g.setColour(C(0xff16241c).withAlpha(0.8f)); g.drawLine(x, y, x + rnd.nextFloat() * 4 - 2, y - 8, 1.2f); }
    }
    else if (which == 1)  // day: soft, slightly washed colours, so saturation shows
    {
        down(C(0xff5b93bd), C(0xffd9dcc9), 0, 320); g.fillAll();
        halo(C(0xb0fff0c8), 210, 120, 230);
        for (auto [x, y, s] : { std::array<float, 3> { 520, 90, 1.0f }, std::array<float, 3> { 800, 150, 0.8f }, std::array<float, 3> { 350, 170, 0.6f } })
        {
            g.setColour(juce::Colours::white.withAlpha(0.75f));
            for (int k = 0; k < 5; ++k) g.fillEllipse(x + (float) k * 26 * s, y - (float) ((k * 7) % 11) * s, 58 * s, 26 * s);
        }
        g.setColour(C(0xff8ba3a8)); g.fillPath(hills(w, h, 330, 150, 0.007f, 2));
        g.setColour(C(0xff7b9181)); g.fillPath(hills(w, h, 350, 90, 0.011f, 5));
        down(C(0xffa7a566), C(0xff6d7f45), 330, h); g.fillPath(hills(w, h, 385, 50, 0.005f, 0.6f));
        for (int i = 0; i < 13; ++i) pine((float) i * 78 + rnd.nextFloat() * 40, 372 + rnd.nextFloat() * 18, 60 + rnd.nextFloat() * 50, i % 4 == 1 ? C(0xffa8743f) : C(0xff55704a));
        g.setColour(C(0xffa25a48)); g.fillRect(600, 320, 180, 110);
        juce::Path roof; roof.addTriangle(582, 324, 798, 324, 690, 262); g.setColour(C(0xff6f4238)); g.fillPath(roof);
        g.setColour(C(0xffe2d6bd)); g.drawRect(660.0f, 360.0f, 60.0f, 70.0f, 4.0f); g.drawLine(660, 360, 720, 430, 3); g.drawLine(720, 360, 660, 430, 3);
        juce::Path road; road.startNewSubPath(300, h); road.quadraticTo(430, 450, 500, 392); road.lineTo(516, 392); road.quadraticTo(500, 460, 520, h); road.closeSubPath();
        g.setColour(C(0xffb7a37c)); g.fillPath(road);
        soldier(g, 250, 480, 2.0f, C(0xff8f5f3c), C(0xffc79a78));
        soldier(g, 860, 450, 1.3f, C(0xff4f6b88), C(0xffc79a78));
        for (int i = 0; i < 260; ++i) { const float x = rnd.nextFloat() * w, y = 440 + rnd.nextFloat() * 100; g.setColour((i % 9 == 0 ? C(0xffc98a4e) : C(0xff7f9150)).withAlpha(0.9f)); g.drawLine(x, y, x + rnd.nextFloat() * 4 - 2, y - 9, 1.4f); }
    }
    else  // arena: a dim corridor and clear target colours
    {
        g.fillAll(C(0xff2b3440));
        juce::Path floor, left, right;
        floor.addQuadrilateral(0, h, w, h, 610, 330, 350, 330);
        left.addQuadrilateral(0, 0, 350, 150, 350, 330, 0, h);
        right.addQuadrilateral(w, 0, 610, 150, 610, 330, w, h);
        down(C(0xff4a4f55), C(0xff7d7a72), 330, h); g.fillPath(floor);
        g.setGradientFill(juce::ColourGradient(C(0xff5d8a8c), 0, 0, C(0xff2c4850), 350, 0, false)); g.fillPath(left);
        g.setGradientFill(juce::ColourGradient(C(0xffb3805e), w, 0, C(0xff5b4238), 610, 0, false)); g.fillPath(right);
        g.setColour(C(0xff151b22)); g.fillRect(350, 150, 260, 180);
        halo(C(0x5070b8d8), 480, 220, 130);
        g.setColour(C(0xff9ccbd8)); g.fillRect(440, 176, 80, 8);
        juce::Path stripe; stripe.addQuadrilateral(0, 330, 350, 252, 350, 264, 0, 366); g.setColour(C(0xffc9a24a)); g.fillPath(stripe);
        for (auto [x, y, s, c] : { std::tuple<float, float, float, juce::uint32> { 130, 380, 120, 0xff8a6a42 }, { 232, 400, 84, 0xff6f7f4c }, { 720, 370, 110, 0xff4d6b8f } })
        {
            g.setColour(C(c)); g.fillRect(x, y, s, s);
            g.setColour(C(c).darker(0.5f)); g.drawRect(x, y, s, s, 5.0f); g.drawLine(x, y, x + s, y + s, 5); g.drawLine(x + s, y, x, y + s, 5);
        }
        soldier(g, 430, 334, 1.3f, C(0xff27303a), C(0xff4a3b33));  // in the shadow of the doorway
        soldier(g, 585, 420, 2.2f, C(0xffa8484c), C(0xffc79a78));
    }
    return img;
}

struct Preview : juce::Component
{
    struct Shot { juce::File file; juce::String name; juce::Image image, thumb; };

    Preview()
    {
        const char* names[] = { "Nuit", "Plein jour", "Intérieur" };
        for (int i = 0; i < 3; ++i) push({}, tx(names[i]), drawScene(i));
    }

    bool add(const juce::File& f)
    {
        const auto img = juce::ImageFileFormat::loadFrom(f);
        if (!img.isValid()) return false;
        const int w = juce::jmin(1280, img.getWidth());
        push(f, f.getFileNameWithoutExtension(), img.rescaled(w, juce::jmax(1, img.getHeight() * w / img.getWidth()), juce::Graphics::mediumResamplingQuality)
                                                     .convertedToFormat(juce::Image::RGB));
        return true;
    }

    void push(const juce::File& f, const juce::String& name, const juce::Image& img) { shots.push_back({ f, name, img, crop(img, 192, 108) }); }

    juce::StringArray files() const
    {
        juce::StringArray list;
        for (auto& s : shots) if (s.file != juce::File()) list.add(s.file.getFullPathName());
        return list;
    }

    static juce::Image crop(const juce::Image& img, int w, int h)
    {
        juce::Image out(juce::Image::RGB, juce::jmax(1, w), juce::jmax(1, h), true);
        juce::Graphics g(out);
        g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
        g.drawImage(img, out.getBounds().toFloat(), juce::RectanglePlacement::fillDestination);
        return out;
    }

    // filterOn: the filter is on the screen already, so the picture is left as it is
    void show(const vv::Values& v, bool filterOn)
    {
        raw = filterOn;
        after = raw ? juce::Image() : filtered(before, v);
        repaint(hero());
    }

    juce::Image swatch(const vv::Values& v) const { return filtered(crop(shots[(size_t) selected].thumb, 104, 64), v); }

    juce::Rectangle<int> hero() const { return getLocalBounds().withTrimmedBottom(82); }
    juce::Rectangle<int> tile(int i) const  // the last one is "+"
    {
        // shortcut: the tiles get narrower as pictures are added; make the strip scroll if people keep more than about 15
        const int n = (int) shots.size() + 1, w = juce::jmin(112, (getWidth() - (n - 1) * 10) / n);
        return { i * (w + 10), getHeight() - 70, w, 70 };
    }
    int at(juce::Point<int> p) const
    {
        for (int i = 0; i <= (int) shots.size(); ++i) if (tile(i).contains(p)) return i;
        return -1;
    }

    void resized() override { refit(); }

    void refit()
    {
        const auto r = hero();
        if (r.isEmpty()) return;
        const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const double k = juce::jmin(d != nullptr ? d->scale : 1.0, 1600.0 / r.getWidth());
        before = crop(shots[(size_t) selected].image, juce::roundToInt(r.getWidth() * k), juce::roundToInt(r.getHeight() * k));
        if (onChange) onChange(false);
    }

    void pick(int i)
    {
        selected = juce::jlimit(0, (int) shots.size() - 1, i);
        refit();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = hero().toFloat();
        const float x = r.getX() + r.getWidth() * split;
        if (g.getClipBounds().intersects(hero()))
        {
            juce::Path shape;
            shape.addRoundedRectangle(r, 20.0f);
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(shape);
            g.drawImage(before, r);
            if (!raw && after.isValid())
            {
                {
                    juce::Graphics::ScopedSaveState right(g);
                    g.reduceClipRegion(r.withLeft(x).toNearestInt());
                    g.drawImage(after, r);
                }
                g.setColour(juce::Colours::white);
                g.fillRect(x - 1.0f, r.getY(), 2.0f, r.getHeight());
                g.fillEllipse(x - 17, r.getCentreY() - 17, 34, 34);
                juce::Path arrows;
                arrows.addTriangle(x - 10, r.getCentreY(), x - 4, r.getCentreY() - 5, x - 4, r.getCentreY() + 5);
                arrows.addTriangle(x + 10, r.getCentreY(), x + 4, r.getCentreY() - 5, x + 4, r.getCentreY() + 5);
                g.setColour(dark);
                g.fillPath(arrows);
                if (split > 0.16f) tag(g, tx("AVANT"), r.getX() + 16, r.getY() + 16, 72);
                if (split < 0.84f) tag(g, tx("APRÈS"), r.getRight() - 88, r.getY() + 16, 72);
            }
            else if (raw) tag(g, tx("FILTRE SUR L'ÉCRAN"), r.getX() + 16, r.getY() + 16, 156);
        }
        for (int i = 0; i <= (int) shots.size(); ++i)
        {
            const auto t = tile(i).toFloat().reduced(1.0f);
            juce::Path shape;
            shape.addRoundedRectangle(t, 12.0f);
            if (i == (int) shots.size())
            {
                g.setColour(juce::Colours::white.withAlpha(i == hover ? 0.12f : 0.06f));
                g.fillPath(shape);
                g.setColour(i == hover ? text : muted);
                g.setFont(font(12.0f, true));
                g.drawFittedText(tx("+ Tes\ncaptures"), t.toNearestInt(), juce::Justification::centred, 2);
                continue;
            }
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.reduceClipRegion(shape);
                g.setOpacity(1.0f);
                g.drawImage(shots[(size_t) i].thumb, t, juce::RectanglePlacement::fillDestination);
                g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack, 0, t.getCentreY(), juce::Colours::black.withAlpha(0.7f), 0, t.getBottom(), false));
                g.fillRect(t);
                g.setColour(text);
                g.setFont(font(11.5f, true));
                g.drawText(shots[(size_t) i].name, t.reduced(9, 6), juce::Justification::bottomLeft, true);
            }
            if (i == selected) { g.setGradientFill(gradientH(t)); g.strokePath(shape, juce::PathStrokeType(2.0f)); }
            else if (i == hover) { g.setColour(juce::Colours::white.withAlpha(0.5f)); g.strokePath(shape, juce::PathStrokeType(1.0f)); }
        }
    }

    static void tag(juce::Graphics& g, const juce::String& s, float x, float y, float w)
    {
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(x, y, w, 26, 13);
        g.setColour(text);
        g.setFont(font(11.5f, true));
        g.drawText(s, juce::Rectangle<float>(x, y, w, 26), juce::Justification::centred, false);
    }

    void slide(const juce::MouseEvent& e)
    {
        split = juce::jlimit(0.0f, 1.0f, (float) (e.x - hero().getX()) / (float) juce::jmax(1, hero().getWidth()));
        repaint(hero());
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        setMouseCursor(hero().contains(e.getPosition()) && !raw ? juce::MouseCursor::LeftRightResizeCursor
                       : at(e.getPosition()) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        setHover(at(e.getPosition()));
    }
    void mouseExit(const juce::MouseEvent&) override { setHover(-1); }
    void setHover(int i) { if (i != hover) { hover = i; repaint(); } }
    void mouseDown(const juce::MouseEvent& e) override { sliding = !raw && hero().contains(e.getPosition()); if (sliding) slide(e); }
    void mouseDrag(const juce::MouseEvent& e) override { if (sliding) slide(e); }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (std::exchange(sliding, false)) return;
        const int i = at(e.getPosition());
        if (i < 0) return;
        if (i == (int) shots.size()) { if (onImport) onImport(); return; }
        if (!e.mods.isPopupMenu()) { pick(i); return; }
        if (shots[(size_t) i].file == juce::File()) return;
        juce::PopupMenu m;
        m.addItem(1, "Ouvrir l'image");
        m.addItem(2, "Retirer de la liste");
        m.showMenuAsync(juce::PopupMenu::Options(), [safe = juce::Component::SafePointer<Preview>(this), file = shots[(size_t) i].file](int r)
        {
            if (safe == nullptr) return;
            if (r == 1) file.startAsProcess();
            if (r != 2) return;
            auto& s = safe->shots;
            s.erase(std::remove_if(s.begin(), s.end(), [&](const Shot& t) { return t.file == file; }), s.end());
            safe->pick(safe->selected);
            if (safe->onChange) safe->onChange(true);
        });
    }

    std::vector<Shot> shots;
    int selected = 1, hover = -1;
    float split = 0.5f;
    bool raw = false, sliding = false;
    juce::Image before, after;
    std::function<void(bool filesChanged)> onChange;
    std::function<void()> onImport;
};
} // namespace ui
