#pragma once
#include "Account.h"
#include "Icons.h"
#include "Auto.h"
#include "Sounds.h"
#include "BinaryData.h"

// The big before / after picture: three Rust screenshots (Facepunch Studios, from the game's Steam page), then the user's own screenshots
namespace ui
{
// Every pixel through the filter, in one pass with tables (about 1 ms for a full HD wide preview).
// last: a picture of the same size nobody else holds is written over: the graphics card keeps its place for it. left, right: only these columns
inline juce::Image through(const juce::Image& source, const vv::Table& t, juce::Image last = {}, int left = 0, int right = 1 << 20)
{
    if (last.getReferenceCount() != 2 || last.getBounds() != source.getBounds() || last.getFormat() != source.getFormat()) last = source.createCopy();  // 2: the caller's and this one
    const juce::Image::BitmapData from(source, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData to(last, juce::Image::BitmapData::readWrite);
    for (int y = 0; y < to.height; ++y)
    {
        const auto* p = from.getPixelPointer(left, y);
        auto* q = to.getPixelPointer(left, y);
        for (int x = left; x < juce::jmin(right, to.width); ++x, p += from.pixelStride, q += to.pixelStride)
        {
            const auto& c = *(const juce::PixelRGB*) p;
            const auto all = t.sum(c.getRed(), c.getGreen(), c.getBlue());
            ((juce::PixelRGB*) q)->setARGB(255, t.of(all, 0), t.of(all, 1), t.of(all, 2));
        }
    }
    return last;
}
inline juce::Image filtered(const juce::Image& source, const vv::Values& v) { return through(source, vv::Table(vv::matrix(v), vv::ramp(v))); }

// The same scene later in the day: 0 as it is, 1 in the middle of the night (3.6 stops darker, a little colder and greyer)
inline juce::Image nightfall(const juce::Image& day, float hour, juce::Image last = {})
{
    auto v = vv::defaults();
    v[vv::saturation] = -35.0f * hour;
    vv::Ramp r {};
    const float dim = std::exp2(-3.6f * hour), tint[] { 1.0f - 0.2f * hour, 1.0f - 0.06f * hour, 1.0f + 0.12f * hour };
    for (size_t c = 0; c < 3; ++c)
        for (size_t i = 0; i < 256; ++i) r[c][i] = vv::clamp01((float) i / 255.0f * dim * tint[c]);
    return through(day, vv::Table(vv::matrix(v), r), std::move(last));
}

// What Vision auto sees of a picture: the same lines as on the real screen (vv::Eye)
inline vv::Light lightOf(const juce::Image& img)
{
    vv::Histogram h {};
    const juce::Image::BitmapData bd(img, juce::Image::BitmapData::readOnly);
    for (int i = 0; i < vv::kEyeLines; ++i)
        for (int x = 0; x < bd.width; x += 4)
        {
            const auto* p = (const juce::PixelRGB*) bd.getPixelPointer(x, vv::eyeLine(i, bd.height));
            ++h[(size_t) vv::luma(p->getRed(), p->getGreen(), p->getBlue())];
        }
    return vv::light(h);
}

struct Preview : juce::Component
{
    struct Shot { juce::File file; juce::String name; const char* data = nullptr; int size = 0; };  // the app's own ones have no file
    static constexpr int kChips = 46;  // the row of scene names under the picture

    static std::vector<Shot> scenes()
    {
        return { { {}, tx("Nuit"), BinaryData::rust_nuit_jpg, BinaryData::rust_nuit_jpgSize },
                  { {}, tx("Plein jour"), BinaryData::rust_jour_jpg, BinaryData::rust_jour_jpgSize },
                  { {}, "Tunnel", BinaryData::rust_tunnel_jpg, BinaryData::rust_tunnel_jpgSize } };
    }
    Preview() { shots = scenes(); }

    void add(const juce::File& f) { shots.push_back({ f, f.getFileNameWithoutExtension() }); }

    static juce::Image load(const Shot& s, int widest = 1280)
    {
        const auto img = s.data != nullptr ? juce::ImageFileFormat::loadFrom(s.data, (size_t) s.size) : juce::ImageFileFormat::loadFrom(s.file);
        if (!img.isValid()) return {};
        const int w = juce::jmin(widest, img.getWidth());
        return img.rescaled(w, juce::jmax(1, img.getHeight() * w / img.getWidth()), juce::Graphics::mediumResamplingQuality).convertedToFormat(juce::Image::RGB);
    }

    bool ownPicture() const { return shots[(size_t) selected].file != juce::File(); }

    // The before / after picture to post: the whole screenshot at its size, cut in two where the line is, with the names and the logo
    juce::Image poster(const vv::Values& v) const
    {
        auto img = load(shots[(size_t) selected], 3840);
        if (!img.isValid()) return {};
        if (hour > 0.0f) img = nightfall(img, hour);  // as it is shown
        const auto lit = filtered(img, v);
        const float k = (float) juce::jmin(img.getWidth(), img.getHeight() * 16 / 9) / 1280.0f, w = (float) img.getWidth() / k, h = (float) img.getHeight() / k;
        const float x = w * juce::jlimit(0.2f, 0.8f, split);
        juce::Graphics g(img);
        g.drawImage(lit, juce::roundToInt(x * k), 0, img.getWidth(), img.getHeight(), juce::roundToInt(x * k), 0, img.getWidth(), img.getHeight());
        g.addTransform(juce::AffineTransform::scale(k));
        g.setColour(juce::Colours::white);
        g.fillRect(x - 1.5f, 0.0f, 3.0f, h);
        tag(g, tx("AVANT"), 28.0f, 28.0f, 84.0f);
        tag(g, tx("APRÈS"), w - 112.0f, 28.0f, 84.0f);
        const auto mark = juce::Rectangle<float>(176.0f, 52.0f).withCentre({ x, h - 56.0f });
        g.setColour(dark);
        g.fillRoundedRectangle(mark, 26.0f);
        drawEye(g, mark.withWidth(52.0f).reduced(11.0f), 0.7f, cyan);
        g.setColour(text);
        g.setFont(font(18.0f, true));
        g.drawText("VX OPTIC", mark.withTrimmedLeft(52.0f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.setFont(font(13.0f));
        g.drawText(vx::Account::address(), juce::Rectangle<float>(w, h).reduced(28.0f, 20.0f), juce::Justification::bottomLeft, false);
        if (!ownPicture())
        {
            g.drawText(tx("Rust © Facepunch Studios"), juce::Rectangle<float>(w, h).reduced(28.0f, 20.0f), juce::Justification::bottomRight, false);
        }
        return img;
    }

    // Pictures are only in memory while the window is on the screen
    void forget()
    {
        if (play.running()) hour = 0.0f;
        play.stop();
        fade.stop();
        dusk.stop();
        settle.stopTimer();
        source = before = scene = after = ghost = {};
    }
    void visibilityChanged() override { if (scene.isNull()) refit(); }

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
        const bool same = raw == filterOn && after.isValid();
        raw = filterOn;
        if (raw) after = {};
        lens = std::make_unique<vv::Table>(vv::times(vv::helpBlind(blind), vv::matrix(v)), vv::ramp(v));
        ready = 1 << 20;
        develop();
        repaint(same ? hero().withLeft(line() - 19) : hero());  // left of the line, nothing changed
    }

    // Only what is right of the line is worked out: the rest when the line goes there
    void develop()
    {
        const int from = juce::jmax(0, (int) ((float) scene.getWidth() * split) - 2);
        if (raw || scene.isNull() || lens == nullptr || from >= ready) return;
        if (after.getReferenceCount() != 1) ready = 1 << 20;  // through() starts from a new copy
        after = through(scene, *lens, after, from, ready);
        ready = from;
    }
    int line() const { return hero().getX() + juce::roundToInt((float) hero().getWidth() * split); }

    // What is shown now fades into what comes next
    void soften()
    {
        if (still || !isShowing() || hero().isEmpty()) return;
        ghost = pictureOf(*this, hero());
        fading = juce::Time::getMillisecondCounterHiRes();
        fade.start();
    }

    // The time of day of the picture, with the slider or by itself (Vision auto just switched on)
    void setHour(float h)
    {
        hour = juce::jlimit(0.0f, 1.0f, h);
        dusk.start();
    }
    void darken()
    {
        if (before.isNull()) return;
        scene = hour > 0.0f ? nightfall(before, hour, scene) : before;
        light = lightOf(scene);
        repaint();
        if (onChange) onChange(false);
    }
    void playNight()
    {
        if (!isShowing()) return;
        playing = juce::Time::getMillisecondCounter();
        play.start();
    }
    static constexpr int kSun = 26;  // room of the icons at both ends of the slider
    juce::Rectangle<int> sky() const
    {
        const int left = tile(chips() - 1).getRight() + 28, w = juce::jmin(300, getWidth() - left);
        return w < 170 ? juce::Rectangle<int>() : juce::Rectangle<int>(getWidth() - w, getHeight() - 34, w, 34);
    }

    juce::Rectangle<int> hero() const { return getLocalBounds().withTrimmedBottom(kChips); }
    juce::String chip(int i) const { return i == (int) shots.size() ? tx("+ Ma capture") : shots[(size_t) i].name; }
    int chips() const { return (int) shots.size() + (tour ? 0 : 1); }
    juce::Rectangle<int> tile(int i) const  // the last one is "+"
    {
        // shortcut: chips past the right edge are cut off; make the row scroll if people keep more than about 6 captures
        static std::map<juce::String, int> widths;  // asked at every mouse move, and slow to work out
        int x = 0;
        for (int k = 0;; ++k)
        {
            const auto [known, fresh] = widths.try_emplace(chip(k));
            if (fresh) known->second = juce::jlimit(64, 150, 28 + juce::GlyphArrangement::getStringWidthInt(font(12.5f, true), chip(k)));
            const int w = known->second;
            if (k == i) return { x, getHeight() - 34, w, 34 };
            x += w + 6;
        }
    }
    int at(juce::Point<int> p) const
    {
        for (int i = 0; i < chips(); ++i) if (tile(i).contains(p)) return i;
        return -1;
    }

    // The window being stretched: the picture it has, larger or smaller, then one made for that size
    void resized() override { if (scene.isNull()) refit(); else settle.startTimer(80); }

    void refit()
    {
        settle.stopTimer();
        const auto r = hero();
        if (r.isEmpty() || !isShowing()) return;
        if (source.isNull()) source = load(shots[(size_t) selected]);
        if (source.isNull()) source = load(shots[(size_t) (selected = 1)]);  // the user's file is gone
        const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
        const double k = juce::jmin(d != nullptr ? d->scale : 1.0, 1600.0 / r.getWidth());
        before = crop(source, juce::roundToInt(r.getWidth() * k), juce::roundToInt(r.getHeight() * k));
        darken();
    }

    void pick(int i)
    {
        selected = juce::jlimit(0, (int) shots.size() - 1, i);
        source = {};
        refit();
        repaint();
    }

    // A picture that fills r, cut to a shape. As a paint rather than behind a mask: a mask costs the graphics card another layer
    static void drawIn(juce::Graphics& g, const juce::Path& shape, const juce::Image& img, juce::Rectangle<float> r)
    {
        g.setFillType(juce::FillType(img, juce::RectanglePlacement(juce::RectanglePlacement::fillDestination).getTransformToFit(img.getBounds().toFloat(), r)));
        g.fillPath(shape);
    }

    void paint(juce::Graphics& g) override
    {
        const auto r = hero().toFloat();
        const float x = r.getX() + r.getWidth() * split;
        if (g.getClipBounds().intersects(hero()))
        {
            juce::Path shape;
            shape.addRoundedRectangle(r, corner(16.0f));
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(hero());
            drawIn(g, shape, scene, r);
            if (!raw && after.isValid())
            {
                {
                    juce::Graphics::ScopedSaveState right(g);
                    g.reduceClipRegion(r.withLeft(x).toNearestInt());
                    drawIn(g, shape, after, r);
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
            if (shots[(size_t) selected].file == juce::File())
            {
                g.setColour(juce::Colours::white.withAlpha(0.7f));
                g.setFont(font(10.5f));
                g.drawText(tx("Rust © Facepunch Studios"), r.reduced(16, 10), juce::Justification::bottomRight, false);
            }
            if (ghost.isValid())
            {
                g.setOpacity(1.0f - easeOut((float) (juce::Time::getMillisecondCounterHiRes() - fading) / kFade));
                g.drawImage(ghost, r);
            }
        }
        if (!g.getClipBounds().intersects(getLocalBounds().removeFromBottom(kChips))) return;
        for (int i = 0; i < chips(); ++i)
        {
            const auto t = tile(i).toFloat();
            const bool on = i == selected;
            g.setColour(on ? text : juce::Colours::white.withAlpha(i == hover ? 0.12f : 0.05f));
            g.fillRoundedRectangle(t, corner(17.0f));
            g.setColour(on ? dark : i == hover ? text : muted);
            g.setFont(font(12.5f, true));
            g.drawText(chip(i), t.reduced(12.0f, 0.0f), juce::Justification::centred, true);
        }
        if (const auto s = sky().toFloat(); !s.isEmpty())
        {
            const auto line = s.reduced((float) kSun + 8.0f, 0.0f).withSizeKeepingCentre(s.getWidth() - 2.0f * kSun - 16.0f, 4.0f);
            const juce::Colour day(0xffffc857), late(0xff6f7dff);
            drawIcon(g, "sun", s.withWidth((float) kSun).withSizeKeepingCentre(20.0f, 20.0f), hour < 0.5f ? day : muted);
            drawIcon(g, "moon", s.withLeft(s.getRight() - (float) kSun).withSizeKeepingCentre(20.0f, 20.0f), hour > 0.5f ? late.brighter(0.3f) : muted);
            g.setGradientFill({ day, line.getX(), 0.0f, late, line.getRight(), 0.0f, false });
            g.fillRoundedRectangle(line, 2.0f);
            g.setColour(text);
            g.fillEllipse(line.getX() + line.getWidth() * hour - 7.0f, line.getCentreY() - 7.0f, 14.0f, 14.0f);
        }
    }

    void setHourAt(int x) { const auto s = sky().reduced(kSun + 8, 0); setHour((float) (x - s.getX()) / (float) juce::jmax(1, s.getWidth())); }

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
        develop();
        repaint(hero());
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        setMouseCursor(hero().contains(e.getPosition()) && !raw ? juce::MouseCursor::LeftRightResizeCursor
                       : at(e.getPosition()) >= 0 || sky().contains(e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        setHover(at(e.getPosition()));
        if (tour && hero().contains(e.getPosition())) slide(e);
    }
    void mouseExit(const juce::MouseEvent&) override { setHover(-1); }
    void setHover(int i) { if (i != hover) { hover = i; repaint(getLocalBounds().removeFromBottom(kChips)); } }
    void mouseDown(const juce::MouseEvent& e) override
    {
        play.stop();
        endFade();
        sliding = !raw && hero().contains(e.getPosition());
        darkening = sky().contains(e.getPosition());
        mouseDrag(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override { if (sliding) slide(e); else if (darkening) setHourAt(e.x); }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (std::exchange(sliding, false) || std::exchange(darkening, false)) return;
        const int i = at(e.getPosition());
        if (i < 0) return;
        if (i == (int) shots.size()) { if (onImport) onImport(); return; }
        if (!e.mods.isPopupMenu()) { chime(vv::Chime::tap); if (i != selected) soften(); pick(i); return; }
        if (shots[(size_t) i].file == juce::File()) return;
        juce::PopupMenu m;
        m.addItem(1, tx("Ouvrir l'image"));
        m.addItem(2, tx("Retirer de la liste"));
        m.showMenuAsync(juce::PopupMenu::Options().withStandardItemHeight(32), [safe = juce::Component::SafePointer<Preview>(this), file = shots[(size_t) i].file](int r)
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

    void endFade() { fade.stop(); ghost = {}; repaint(hero()); }

    static constexpr float kFade = 280.0f;
    juce::Image ghost;
    double fading = 0.0;
    Motion fade { *this, [this](float) { if (juce::Time::getMillisecondCounterHiRes() - fading >= kFade) { endFade(); return false; } repaint(hero()); return true; } };
    Motion dusk { *this, [this](float) { darken(); return false; } };  // once per refresh, however many times the mouse moved
    juce::TimedCallback settle { [this] { refit(); } };
    std::vector<Shot> shots;
    int selected = 1, hover = -1;
    int blind = vv::seesAll;  // colour blindness correction to show, when it is not on the screen already
    float split = 0.5f;
    float hour = 0.0f;
    bool raw = false, sliding = false, darkening = false;
    bool tour = false;  // beside the sign-in: the line follows the mouse, and no picture of one's own
    juce::Image source, before, scene, after;  // the picture, as large as here, at that hour, with the filter
    std::unique_ptr<vv::Table> lens;           // the filter, and from which column "after" went through it
    int ready = 0;
    vv::Light light;                   // of the scene
    juce::uint32 playing = 0;
    Motion play { *this, [this](float)  // day to night and back, 5 s
    {
        const float t = (float) (juce::Time::getMillisecondCounter() - playing) / 5000.0f;
        setHour(t >= 1.0f ? 0.0f : 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * t));
        return t < 1.0f;
    }, true };
    std::function<void(bool filesChanged)> onChange;
    std::function<void()> onImport;
};

// Beside the sign-in: the filter on the pictures of the game, under the mouse
struct Taste : juce::Component
{
    Taste()
    {
        styleLabel(title, 22.0f, text, true);
        title.setText(tx("Essaie, avant de te connecter"), juce::dontSendNotification);
        styleLabel(said, 14.0f, muted, false);
        said.setText(tx("Passe la souris sur l'image. C'est le profil Jeu, il est gratuit"), juce::dontSendNotification);
        view.tour = true;
        view.selected = 2;  // the tunnel: somebody is in there
        view.split = still ? 0.4f : 0.96f;
        view.onChange = [this](bool) { view.show(vv::presetValues(vv::presets[1]), false); };  // another picture, another hour
        view.onChange(false);
        for (auto* c : std::initializer_list<juce::Component*> { &title, &said, &view }) addAndMakeVisible(c);
        sweep.start();
    }
    void paint(juce::Graphics& g) override
    {
        g.setColour(bg);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), corner(14.0f));
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced(18, 20);
        title.setBounds(r.removeFromTop(30));
        said.setBounds(r.removeFromTop(24));
        r.removeFromTop(12);
        view.setBounds(r);
    }

private:
    juce::Label title, said;
    Preview view;
    Motion sweep { view, [this](float s)  // the line shows by itself what it does, once
    {
        if (view.scene.isNull()) view.refit();  // no picture while the window is away
        if (view.scene.isNull()) return true;
        if (view.hero().contains(view.getMouseXYRelative())) return false;
        view.split += (0.4f - view.split) * towards(s, 0.35f);
        view.develop();
        view.repaint(view.hero());
        return view.split > 0.405f;
    } };
};
} // namespace ui
