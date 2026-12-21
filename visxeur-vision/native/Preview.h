#pragma once
#include "Theme.h"
#include "Filter.h"
#include "BinaryData.h"

// The big before / after picture: three Rust screenshots (Facepunch Studios, from the game's Steam page), then the user's own screenshots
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

struct Preview : juce::Component
{
    struct Shot { juce::File file; juce::String name; juce::Image image, thumb; };

    Preview()
    {
        auto builtIn = [this](const char* name, const char* data, int size)
        {
            push({}, tx(name), juce::ImageFileFormat::loadFrom(data, (size_t) size).convertedToFormat(juce::Image::RGB));
        };
        builtIn("Nuit", BinaryData::rust_nuit_jpg, BinaryData::rust_nuit_jpgSize);
        builtIn("Plein jour", BinaryData::rust_jour_jpg, BinaryData::rust_jour_jpgSize);
        builtIn("Tunnel", BinaryData::rust_tunnel_jpg, BinaryData::rust_tunnel_jpgSize);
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
            if (shots[(size_t) selected].file == juce::File())
            {
                g.setColour(juce::Colours::white.withAlpha(0.7f));
                g.setFont(font(10.5f));
                g.drawText(tx("Rust © Facepunch Studios"), r.reduced(16, 10), juce::Justification::bottomRight, false);
            }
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
