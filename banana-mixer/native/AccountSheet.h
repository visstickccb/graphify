#pragma once
#include "Account.h"
#include "Icons.h"

// The account window of VX Optic and Visxeur Audio: sign in, follow the sign-in, see one's rank
namespace ui
{
// "Continue with Discord / Google", in those brands' own colours
struct ProviderButton : juce::Button
{
    explicit ProviderButton(bool isDiscord) : juce::Button(isDiscord ? tx("Continuer avec Discord") : tx("Continuer avec Google")), discord(isDiscord) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        const auto r = getLocalBounds().toFloat();
        const auto fill = discord ? juce::Colour(0xff5865f2) : juce::Colours::white;
        g.setColour(down ? fill.darker(0.15f) : over ? (discord ? fill.brighter(0.12f) : fill.darker(0.06f)) : fill);
        g.fillRoundedRectangle(r, 13.0f);
        const auto ink = discord ? juce::Colours::white : juce::Colour(0xff1f1f1f);
        g.setFont(font(16.0f, true));
        const float w = juce::GlyphArrangement::getStringWidth(font(16.0f, true), getButtonText()), x = r.getCentreX() - (w + 36.0f) * 0.5f;
        mark(g, { x, r.getCentreY() - 12.0f, 24.0f, 24.0f });
        g.setColour(ink);
        g.drawText(getButtonText(), juce::Rectangle<float>(x + 36.0f, r.getY(), w + 8.0f, r.getHeight()), juce::Justification::centredLeft, false);
    }

private:
    void mark(juce::Graphics& g, juce::Rectangle<float> box) const
    {
        struct Piece { juce::uint32 colour; const char* d; };
        static const Piece one[] { { 0xffffffff, "M20.3 4.4A19.8 19.8 0 0 0 15.4 2.9 0.07 0.07 0 0 0 15.35 2.92C15.14 3.3 14.9 3.8 14.74 4.17 12.9 3.9 11.06 3.9 9.25 4.17 9.09 3.78 8.85 3.3 8.64 2.92A0.08 0.08 0 0 0 8.56 2.88 19.7 19.7 0 0 0 3.68 4.4 0.07 0.07 0 0 0 3.65 4.42C0.53 9.05 -0.32 13.58 0.1 18.06A0.08 0.08 0 0 0 0.13 18.11C2.18 19.62 4.17 20.54 6.12 21.14A0.08 0.08 0 0 0 6.21 21.12C6.67 20.49 7.08 19.82 7.43 19.12A0.08 0.08 0 0 0 7.39 19.02C6.74 18.77 6.12 18.47 5.52 18.13A0.08 0.08 0 0 1 5.51 18C5.64 17.9 5.76 17.81 5.88 17.71A0.07 0.07 0 0 1 5.96 17.7C9.89 19.49 14.14 19.49 18.02 17.7A0.07 0.07 0 0 1 18.1 17.71C18.22 17.81 18.35 17.9 18.47 18A0.08 0.08 0 0 1 18.47 18.13C17.87 18.48 17.25 18.77 16.59 19.02A0.08 0.08 0 0 0 16.55 19.12C16.91 19.82 17.33 20.48 17.78 21.12A0.08 0.08 0 0 0 17.86 21.14C19.82 20.54 21.81 19.62 23.86 18.11A0.08 0.08 0 0 0 23.9 18.06C24.4 12.88 23.06 8.38 20.35 4.4A0.06 0.06 0 0 0 20.3 4.4ZM8.02 15.33C6.84 15.33 5.86 14.25 5.86 12.91 5.86 11.58 6.82 10.49 8.02 10.49 9.23 10.49 10.2 11.59 10.18 12.91 10.18 14.25 9.22 15.33 8.02 15.33ZM15.99 15.33C14.81 15.33 13.84 14.25 13.84 12.91 13.84 11.58 14.79 10.49 15.99 10.49 17.2 10.49 18.17 11.59 18.15 12.91 18.15 14.25 17.2 15.33 15.99 15.33Z" } },
            four[] { { 0xffea4335, "M24 9.5C27.54 9.5 30.71 10.72 33.21 13.1L40.06 6.25C35.9 2.38 30.47 0 24 0 14.62 0 6.51 5.38 2.56 13.22L10.54 19.41C12.43 13.72 17.74 9.5 24 9.5Z" },
                     { 0xff4285f4, "M46.98 24.55C46.98 22.98 46.83 21.46 46.6 20H24V29.02H36.94C36.36 31.98 34.68 34.5 32.16 36.2L39.89 42.2C44.4 38.02 46.98 31.84 46.98 24.55Z" },
                     { 0xfffbbc05, "M10.53 28.59C10.05 27.14 9.77 25.6 9.77 24 9.77 22.4 10.04 20.86 10.53 19.41L2.55 13.22C0.92 16.46 0 20.12 0 24 0 27.88 0.92 31.54 2.56 34.78L10.53 28.59Z" },
                     { 0xff34a853, "M24 48C30.48 48 35.93 45.87 39.89 42.19L32.16 36.19C30.01 37.64 27.24 38.49 24 38.49 17.74 38.49 12.43 34.27 10.53 28.58L2.55 34.77C6.51 42.62 14.62 48 24 48Z" } };
        const float k = box.getWidth() / (discord ? 24.0f : 48.0f);
        const auto t = juce::AffineTransform::scale(k).translated(box.getX(), box.getY());
        auto draw = [&](const Piece& p) { auto path = juce::Drawable::parseSVGPath(p.d); path.setUsingNonZeroWinding(false); g.setColour(juce::Colour(p.colour)); g.fillPath(path, t); };
        if (discord) for (auto& p : one) draw(p); else for (auto& p : four) draw(p);
    }
    const bool discord;
};

struct AccountSheet : juce::Component, private juce::Timer
{
    enum Rank { basic, booster, premium };
    struct Perk { juce::String text; Rank from; };
    std::vector<Perk> perks;

    AccountSheet(vx::Account& a, bool soundApp, std::vector<Perk> p) : perks(std::move(p)), account(a), sound(soundApp)
    {
        styleLabel(title, 27.0f, text, true);
        styleLabel(sub, 14.0f, muted, false, juce::Justification::topLeft);
        sub.setMinimumHorizontalScale(1.0f);
        discordBtn.onClick = [this] { error = {}; account.login("discord"); };
        googleBtn.onClick = [this] { error = {}; account.login("google"); };
        main.onClick = [this] { if (inviting) copyLink(); else if (account.busy()) account.reopen(); else if (must.isNotEmpty() && unlinked()) juce::URL(account.accountUrl()).launchInDefaultBrowser(); else juce::URL(account.inviteUrl()).launchInDefaultBrowser(); };
        second.onClick = [this] { if (account.busy()) account.cancelLogin(); else juce::URL(account.accountUrl()).launchInDefaultBrowser(); };
        out.onClick = [this] { account.logout(); };
        close.onClick = [this] { if (onClose) onClose(); };
        close.setTooltip(tx("Fermer"));
        for (auto* b : { &main, &second, &out, &use }) momentary(*b);
        main.setToggleState(true, juce::dontSendNotification);
        friends.onClick = [this] { invite(!inviting); };
        use.onClick = [this] { useCode(); };
        theirs.setFont(font(16.0f, true));
        theirs.setIndents(14, 0);
        theirs.setJustification(juce::Justification::centredLeft);
        theirs.setInputRestrictions(6, "ABCDEFGHJKLMNPQRSTUVWXYZabcdefghjklmnpqrstuvwxyz23456789");
        theirs.setTextToShowWhenEmpty(tx("Le code d'un ami"), muted);
        theirs.setColour(juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha(0.06f));
        theirs.setColour(juce::TextEditor::outlineColourId, juce::Colours::white.withAlpha(0.16f));
        theirs.setColour(juce::TextEditor::focusedOutlineColourId, cyan.withAlpha(0.8f));
        theirs.setColour(juce::TextEditor::textColourId, text);
        theirs.setColour(juce::CaretComponent::caretColourId, cyan);
        theirs.onReturnKey = [this] { useCode(); };
        theirs.onEscapeKey = [this] { if (onClose) onClose(); };
        for (auto* c : std::initializer_list<juce::Component*> { &title, &sub, &discordBtn, &googleBtn, &main, &second, &out, &close, &friends, &theirs, &use }) addAndMakeVisible(c);
        setWantsKeyboardFocus(true);
        gap = account.connected() ? 0.0f : kGap;
        account.refresh();
        timerCallback();
        startTimerHz(10);
    }

    void say(const juce::String& m) { error = m; refresh(); }  // trouble from the account, shown in the window
    std::function<void()> onClose;
    // The app needs a Discord account: no way around this window, and nothing but Discord in it
    void insist(const juce::String& why) { must = why; setOpaque(true); refresh(); }  // opaque: the app behind it is not drawn for nothing

    bool keyPressed(const juce::KeyPress& k) override
    {
        if (k != juce::KeyPress::escapeKey) return false;
        if (onClose) onClose();
        return true;
    }
    void mouseDown(const juce::MouseEvent& e) override { if (!panel().contains(e.getPosition()) && onClose) onClose(); }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(must.isEmpty() ? juce::Colours::black.withAlpha(0.62f) : bg);
        const auto p = panel().toFloat();
        juce::Path shape;
        shape.addRoundedRectangle(p, 22.0f);
        boxShadow(g, p, 22.0f, 0.6f, 46, 18);
        g.setColour(juce::Colour(0xff17191e));
        g.fillPath(shape);
        {
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(shape);
            paintArt(g, art().toFloat());
        }
        if (account.busy()) paintCode(g);
        else if (inviting) paintInvite(g);
        else if (account.connected()) paintMe(g);
        else paintNotes(g);
    }

    void resized() override
    {
        auto r = body();
        close.setBounds(panel().getRight() - 48, panel().getY() + 14, 34, 34);
        const int s = state();
        const bool in = s == 3 && !inviting;
        friends.setBounds(art().reduced(22, 20).removeFromBottom(46));
        r.removeFromTop(in ? 4 : s == 0 && !google() ? 76 : 42);
        title.setBounds(in ? r.removeFromTop(38).withTrimmedLeft(82) : r.removeFromTop(38));
        sub.setBounds((in ? r.removeFromTop(30).withTrimmedLeft(82) : r.removeFromTop(48)).expanded(0, 2));
        r.removeFromTop(in ? 14 : 18);
        content = r;
        auto low = r.removeFromBottom(46);
        discordBtn.setBounds(content.withHeight(56));
        googleBtn.setBounds(content.withHeight(56).translated(0, 68));
        if (main.isVisible()) { main.setBounds(low.removeFromLeft(146).expanded(3, 0)); low.removeFromLeft(8); }
        second.setBounds(low.removeFromLeft(account.busy() ? 110 : 146).expanded(3, 0));
        out.setBounds(low.removeFromRight(124).expanded(3, 0));
        auto line = content.withTrimmedTop(142).removeFromTop(44);
        use.setBounds(line.removeFromRight(110).expanded(3, 0));
        theirs.setBounds(line.withTrimmedRight(8));
    }

private:
    static constexpr float kGap = 0.92f;  // the logo's opening, radians
    juce::Rectangle<int> panel() const { return getLocalBounds().withSizeKeepingCentre(820, 506).translated(0, -12); }
    juce::Rectangle<int> art() const { return panel().removeFromLeft(300); }
    juce::Rectangle<int> body() const { return panel().withTrimmedLeft(300).reduced(40, 34); }

    bool google() const { return account.google() && must.isEmpty(); }
    bool unlinked() const { return state() == 3 && account.known() && account.discordName().isEmpty(); }
    int state() const { return account.busy() ? (account.code().isEmpty() ? 1 : 2) : account.connected() ? 3 : 0; }

    void timerCallback() override
    {
        ++frame;
        const int s = state();
        const auto now = juce::String(s) + (account.google() ? "g" : "") + account.grade() + account.displayName() + account.discordName() + account.code();
        if (now != shown) { shown = now; refresh(); }
        if (rolls()) ring.start();
        if (s != 0 && frame % 10 == 0) repaint(body());
        if (must.isNotEmpty() && unlinked() && frame % 50 == 0) account.refresh();  // the player is linking it in the browser
    }

    // The logo's ring: open, then turning while the browser works, closed once connected
    float opening() const { return state() == 3 ? 0.0f : kGap; }
    bool rolls() const { return account.busy() || std::abs(opening() - gap) > 0.004f; }
    bool roll(float seconds)
    {
        gap += (opening() - gap) * towards(seconds, 0.22f);
        if (account.busy()) turn += seconds * 2.55f;
        repaint(art());
        if (state() == 1) repaint(body());  // the light in the empty cells
        return rolls();
    }

    void refresh()
    {
        const int s = state();
        if (s != 3) inviting = false;
        friends.setVisible(s == 3);
        friends.setButtonText(inviting ? tx("Mon compte") : tx("Inviter un ami"));
        theirs.setVisible(inviting && (bool) code["saisir"]);
        use.setVisible(theirs.isVisible());
        title.setText(inviting ? tx("Invite un ami") : s == 3 ? account.displayName() : s == 0 ? (must.isEmpty() ? tx("Connecte-toi") : tx("Connecte ton Discord")) : tx("Valide dans ton navigateur"), juce::dontSendNotification);
        sub.setText(inviting ? tx("Envoie-lui ton lien. Dès qu'il crée son compte, vous gagnez tous les deux 24 h de Premium.")
                    : s == 3 ? (!account.known() ? juce::String() : account.discordName().isNotEmpty() ? tx("Discord lié : ") + account.discordName() : must.isNotEmpty() ? tx("Lie ton Discord pour continuer.") : tx("Discord pas encore lié : ton grade ne peut pas être reconnu."))
                    : s == 0 ? (must.isNotEmpty() ? must : tx("Pour retrouver ton grade et ouvrir le forum, dans VX Optic comme dans Visxeur Audio."))
                             : tx("Vérifie que la page affiche bien ce code, puis clique sur Activer."), juce::dontSendNotification);
        discordBtn.setVisible(s == 0);
        googleBtn.setVisible(s == 0 && google());
        close.setVisible(must.isEmpty());
        main.setVisible(inviting ? code.isObject() : s == 2 || (s == 3 && (!account.premium() || (must.isNotEmpty() && unlinked()))));
        main.setButtonText(inviting ? tx("Copier le lien") : s == 2 ? tx("Rouvrir la page") : must.isNotEmpty() && unlinked() ? tx("Lier mon Discord") : tx("Passer Premium"));
        second.setVisible(s != 0 && !inviting);
        second.setButtonText(s == 3 ? (must.isEmpty() && unlinked() ? tx("Lier mon Discord") : tx("Gérer mon compte")) : tx("Annuler"));
        out.setVisible(s == 3 && !inviting);
        resized();
        repaint();
    }

    // The app's logo, huge, on its own colour
    void paintArt(juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour(cyan);
        g.fillRect(r);
        const auto c = r.getCentre().translated(0.0f, -14.0f);
        const float rad = 86.0f, open = juce::MathConstants<float>::pi * 0.36f + turn;
        juce::Path ring;
        ring.addCentredArc(c.x, c.y, rad, rad, 0.0f, open + gap * 0.5f, open - gap * 0.5f + juce::MathConstants<float>::twoPi, true);
        g.setColour(dark);
        g.strokePath(ring, juce::PathStrokeType(34.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colours::white);
        if (sound)
            for (int i = -1; i <= 1; ++i) g.fillRoundedRectangle(c.x + (float) i * 25.0f - 8.0f, c.y - (i == 0 ? 32.0f : 17.0f), 16.0f, i == 0 ? 64.0f : 34.0f, 8.0f);
        else g.fillEllipse(c.x - 27.0f, c.y - 27.0f, 54.0f, 54.0f);
        g.setColour(dark);
        g.setFont(font(17.0f, true));
        g.drawText(tx("Un seul compte Visxeur"), r.removeFromBottom(friends.isVisible() ? 106.0f : 74.0f).removeFromTop(24.0f), juce::Justification::centred, false);
    }

    // Invite a friend: my code, my link, and the box for a friend's code on a new account
    void invite(bool open)
    {
        inviting = open;
        note_ = {};
        if (open)
            account.call("/visxeur/api/parrainage", {}, [self = juce::Component::SafePointer<AccountSheet>(this)](int st, juce::var r)
            {
                if (self == nullptr) return;
                if (st == 200) self->code = r;
                else self->answer(tx("Site Visxeur injoignable, vérifie ta connexion."), true);
                self->refresh();
            });
        refresh();
    }
    void answer(const juce::String& t, bool isBad) { note_ = t; bad = isBad; repaint(); }
    void copyLink()
    {
        juce::SystemClipboard::copyTextToClipboard(code["lien"].toString());
        answer(tx("Lien copié : colle-le à ton ami."), false);
    }
    void useCode()
    {
        auto* o = new juce::DynamicObject();
        o->setProperty("code", theirs.getText());
        account.call("/visxeur/api/parrainage", juce::var(o), [self = juce::Component::SafePointer<AccountSheet>(this)](int st, juce::var r)
        {
            if (self == nullptr) return;
            const auto e = r["erreur"].toString();
            if (st == 200) { self->invite(true); self->account.refresh(); }
            self->answer(st == 200 ? tx("24 h de Premium offertes, à toi et à ton ami !") : e.isNotEmpty() ? tx(e) : tx("Site Visxeur injoignable, vérifie ta connexion."), st != 200);
        });
    }

    void paintInvite(juce::Graphics& g)
    {
        auto r = content.toFloat();
        cells(g, r.removeFromTop(66.0f), code["code"].toString(), 6);
        r.removeFromTop(14.0f);
        const int n = (int) code["invites"];
        g.setColour(muted);
        g.setFont(font(13.5f));
        g.drawText(n == 0 ? tx("Ton code, à donner à qui tu veux") : juce::String(n) + (n > 1 ? tx(" amis invités") : tx(" ami invité")), r.removeFromTop(24.0f), juce::Justification::centredLeft, false);
        if (note_.isNotEmpty()) note(g, content.toFloat().withTrimmedTop(196.0f).removeFromTop(26.0f), bad ? "close" : "check", note_, bad ? hot : cyan);
    }

    void note(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& icon, const juce::String& t, juce::Colour c)
    {
        drawIcon(g, icon, r.removeFromLeft(18.0f).withSizeKeepingCentre(17.0f, 17.0f), c, 1.6f);
        r.removeFromLeft(12.0f);
        g.setColour(c == cyan ? text : c);
        g.setFont(font(13.0f, c == cyan));
        g.drawText(t, r, juce::Justification::centredLeft, true);
    }

    void paintNotes(juce::Graphics& g)
    {
        auto r = content.toFloat().withTrimmedTop(google() ? 148.0f : 80.0f);
        if (error.isNotEmpty()) note(g, r.removeFromTop(28.0f), "close", error, hot);
        else note(g, r.removeFromTop(28.0f), "spark", tx("Nouveau compte : 2 h de Premium offertes"), cyan);
        note(g, r.removeFromTop(28.0f), "lock", tx("L'appli ne voit jamais ton mot de passe"), muted);
    }

    void paintCode(juce::Graphics& g)
    {
        auto r = content.toFloat();
        auto row = r.removeFromTop(66.0f);
        const auto shown_ = account.code();
        cells(g, row, shown_, 8);
        if (shown_.isEmpty()) { if (isShowing()) repaint(row.toNearestInt()); return; }
        r.removeFromTop(22.0f);
        const int s = account.codeSeconds();
        const auto bar = r.removeFromTop(4.0f);
        g.setColour(juce::Colours::white.withAlpha(0.1f));
        g.fillRoundedRectangle(bar, 2.0f);
        g.setColour(cyan);
        g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * juce::jmin(1.0f, (float) s / 600.0f)), 2.0f);
        g.setColour(muted);
        g.setFont(font(13.0f));
        g.drawText(tx("Valable encore ") + juce::String(s / 60) + " min " + juce::String(s % 60).paddedLeft('0', 2), r.removeFromTop(34.0f), juce::Justification::centredLeft, false);
    }

    // A code, one letter per cell, in two halves
    void cells(juce::Graphics& g, juce::Rectangle<float> row, const juce::String& code_, int n)
    {
        const float gapX = 6.0f, middle = 18.0f, w = (row.getWidth() - (float) (n - 2) * gapX - middle) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const auto cell = juce::Rectangle<float>(row.getX() + (float) i * (w + gapX) + (i >= n / 2 ? middle - gapX : 0.0f), row.getY(), w, row.getHeight());
            // While the site has not answered yet, a light runs through the empty cells
            const float glow_ = code_.isEmpty() ? 0.05f + 0.1f * juce::jmax(0.0f, 1.0f - std::abs(std::fmod(turn * 4.0f, 12.0f) - (float) i) / 2.5f) : 0.08f;
            g.setColour(juce::Colours::white.withAlpha(glow_));
            g.fillRoundedRectangle(cell, 12.0f);
            g.setColour(text);
            g.setFont(font(28.0f, true));
            g.drawText(code_.substring(i, i + 1), cell, juce::Justification::centred, false);
        }
    }

    void paintMe(juce::Graphics& g)
    {
        const auto rank = account.premium() ? premium : account.booster() ? booster : basic;
        const auto grade = gradeOf(account.grade());
        const auto tint = grade.colour;
        const auto b = body().toFloat();
        const auto face = juce::Rectangle<float>(b.getX(), b.getY() + 4.0f, 62.0f, 62.0f);
        g.setColour(tint);
        g.drawEllipse(face.reduced(1.5f), 3.0f);
        g.setColour(tint.withAlpha(0.2f));
        g.fillEllipse(face.reduced(6.0f));
        g.setColour(text);
        g.setFont(font(24.0f, true));
        g.drawText(account.displayName().substring(0, 1).toUpperCase(), face, juce::Justification::centred, false);

        auto r = content.toFloat();
        r.removeFromTop(8.0f);
        const auto left = account.trialLeft() / 60000;
        const auto label = account.grade() == "ceo" || account.grade() == "staff" || account.grade() == "streamer" ? grade.name + tx(", tout est ouvert") : left > 0 && rank == premium ? tx("Premium offert : encore ") + (left >= 60 ? juce::String(left / 60) + " h " + juce::String(left % 60).paddedLeft('0', 2) : juce::String(juce::jmax((juce::int64) 1, left)) + " min")
                         : grade.name;
        auto pillBox = r.removeFromTop(30.0f);
        pillBox = pillBox.withWidth(juce::GlyphArrangement::getStringWidth(font(13.5f, true), label) + 30.0f);
        g.setColour(tint);
        g.fillRoundedRectangle(pillBox, 15.0f);
        g.setColour(rank == basic ? text : rank == booster ? juce::Colours::white : dark);
        g.setFont(font(13.5f, true));
        g.drawText(label, pillBox, juce::Justification::centred, false);
        r.removeFromTop(16.0f);
        for (auto& p : perks)
        {
            auto row = r.removeFromTop(36.0f);
            const bool has = rank >= p.from;
            drawIcon(g, has ? "check" : "lock", row.removeFromLeft(20.0f).withSizeKeepingCentre(18.0f, 18.0f), has ? cyan : muted.withAlpha(0.7f), has ? 2.2f : 1.6f);
            row.removeFromLeft(14.0f);
            if (!has)
            {
                const auto needed = gradeOf(p.from == booster ? "booster" : "premium");
                g.setColour(needed.colour);
                g.setFont(font(12.0f, true));
                g.drawText(needed.name, row.removeFromRight(70.0f), juce::Justification::centredRight, false);
            }
            g.setColour(has ? text : muted);
            g.setFont(font(14.0f));
            g.drawText(p.text, row, juce::Justification::centredLeft, true);
        }
    }

    vx::Account& account;
    const bool sound;
    juce::Label title, sub;
    ProviderButton discordBtn { true }, googleBtn { false };
    Pill main { "", Pill::Look::grad }, second { "" }, out { tx("Se déconnecter") };
    struct Cross : juce::Button
    {
        Cross() : juce::Button(tx("Fermer")) {}
        void paintButton(juce::Graphics& g, bool over, bool) override
        {
            g.setColour(juce::Colours::white.withAlpha(over ? 0.12f : 0.0f));
            g.fillEllipse(getLocalBounds().toFloat());
            drawIcon(g, "close", getLocalBounds().toFloat().reduced(8.0f), over ? ui::text : muted);
        }
    } close;
    // On the logo's own colour, so dark
    struct Friends : juce::Button
    {
        Friends() : juce::Button({}) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            g.setColour(dark.withAlpha(down ? 0.8f : over ? 0.9f : 1.0f));
            g.fillRoundedRectangle(getLocalBounds().toFloat(), 13.0f);
            g.setColour(juce::Colours::white);
            g.setFont(font(15.0f, true));
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred, false);
        }
    } friends;
    juce::TextEditor theirs;
    Pill use { tx("Valider"), Pill::Look::plain };
    bool inviting = false, bad = false;
    juce::var code;       // what the site says of my code
    juce::String note_;   // the last answer, in the invite page
    juce::Rectangle<int> content;
    juce::String shown, error, must;  // must: why the app can not be used without an account
    float gap = kGap, turn = 0.0f;
    Motion ring { *this, [this](float seconds) { return roll(seconds); } };
    int frame = 0;
};
}
