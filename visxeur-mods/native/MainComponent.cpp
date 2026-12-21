#include "MainComponent.h"
#include "BinaryData.h"

using ui::tx;

namespace
{
constexpr int kHeader = 58;
const char* runKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\VisxeurMods";

// Starts with Windows only while a mod needs the app running (centred icons)
void setAutostart(bool on)
{
#if JUCE_WINDOWS
    if (on)
        juce::WindowsRegistry::setValue(runKey, "\"" + juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName() + "\" --minimized");
    else
        juce::WindowsRegistry::deleteValue(runKey);
#else
    juce::ignoreUnused(on, runKey);
#endif
}
}

namespace ui
{
// One mod: name, what it does, and an on/off switch on the right
struct ModCard : juce::Component
{
    const vm::Mod& mod;
    bool on = false, over = false;
    std::function<void()> onToggle;

    explicit ModCard(const vm::Mod& m) : mod(m) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.07f : 0.04f));
        g.fillRoundedRectangle(r, 18.0f);
        if (on)
        {
            g.setGradientFill(juce::ColourGradient(magenta.withAlpha(0.6f), r.getTopLeft(), cyan.withAlpha(0.45f), r.getBottomRight(), false));
            g.drawRoundedRectangle(r, 18.0f, 1.2f);
        }
        else
        {
            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.drawRoundedRectangle(r, 18.0f, 1.0f);
        }
        auto t = r.reduced(22.0f, 14.0f);
        auto sw = t.removeFromRight(56.0f).withSizeKeepingCentre(56.0f, 30.0f);
        t.removeFromRight(16.0f);
        g.setColour(ui::text);
        g.setFont(font(16.0f, true));
        g.drawText(tx(mod.name), t.removeFromTop(24.0f), juce::Justification::centredLeft, true);
        g.setColour(muted);
        g.setFont(font(13.0f));
        juce::String d = tx(mod.desc);
        if (mod.restart) d << tx("  (Explorateur à redémarrer)");
        g.drawFittedText(d, t.toNearestInt(), juce::Justification::topLeft, 2, 1.0f);

        juce::Path track;
        track.addRoundedRectangle(sw, 15.0f);
        if (on) { glow(g, track, magenta.withAlpha(0.35f), 10); g.setGradientFill(gradientH(sw)); }
        else g.setColour(juce::Colours::white.withAlpha(0.12f));
        g.fillPath(track);
        g.setColour(on ? dark : ui::text.withAlpha(0.8f));
        g.fillEllipse(on ? sw.getRight() - 27.0f : sw.getX() + 3.0f, sw.getY() + 3.0f, 24.0f, 24.0f);
    }

    void mouseUp(const juce::MouseEvent& e) override { if (getLocalBounds().contains(e.getPosition()) && onToggle) onToggle(); }
    void mouseEnter(const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { over = false; repaint(); }
};

// The cards of the selected category, laid out in two columns
struct ModList : juce::Component
{
    std::vector<std::unique_ptr<ModCard>> cards;

    void show(int category, int width)
    {
        cards.clear();
        for (auto& m : vm::catalog())
            if (m.category == category) addAndMakeVisible(*cards.emplace_back(std::make_unique<ModCard>(m)));
        const int cols = width > 900 ? 2 : 1, rows = ((int) cards.size() + cols - 1) / cols;
        setSize(width, rows * 112);
    }

    void resized() override
    {
        const int cols = getWidth() > 900 ? 2 : 1, w = (getWidth() - 16 * (cols - 1)) / cols;
        for (size_t i = 0; i < cards.size(); ++i)
            cards[i]->setBounds((int) (i % cols) * (w + 16), (int) (i / cols) * 112, w, 96);
    }
};
}

// The Bureau mods and the centred icons are kept alive by this app, so it asks the engine whether each one is on
static bool modOnIn(const vm::Store& store, const char* id) { return vm::isOn(*vm::find(id), store); }
#define modOn(id) modOnIn(store, id)

MainComponent::MainComponent()
{
    setOpaque(true);
    vm::lowFootprint();
    juce::LookAndFeel::setDefaultLookAndFeel(&ui::theme());

    juce::PropertiesFile::Options opts;
    opts.applicationName = "VisxeurMods";
    opts.folderName = "VisxeurMods";
    opts.filenameSuffix = ".settings";
    opts.osxLibrarySubFolder = "Application Support";
    props = std::make_unique<juce::PropertiesFile>(opts);
    // Originals saved before each mod: kept on disk, so "off" still restores them after a reboot or an update
    const auto saved = juce::JSON::parse(props->getValue("store"));  // kept alive: the object below points into it
    if (auto* o = saved.getDynamicObject())
        for (auto& p : o->getProperties()) store[p.name.toString().toStdString()] = p.value.toString().toStdString();
    logo = juce::ImageCache::getFromMemory(BinaryData::logo_png, BinaryData::logo_pngSize);

    ui::styleLabel(brand, 16.0f, ui::text, true);
    brand.setText("VX CORE", juce::dontSendNotification);
    brand.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(brand);
    ui::styleLabel(heading, 24.0f, ui::text, true);
    ui::styleLabel(sub, 13.0f, ui::muted);
    sub.setText(tx("Clique sur un mod pour l'activer. Le couper remet exactement le réglage d'avant."), juce::dontSendNotification);
    addAndMakeVisible(heading);
    addAndMakeVisible(sub);

    for (int i = 0; i < 5; ++i)
    {
        auto& t = *tabs.emplace_back(std::make_unique<ui::Pill>(tx(vm::categories[i]), ui::Pill::Look::chan));
        ui::momentary(t);
        t.onClick = [this, i] { selectTab(i); };
        addAndMakeVisible(t);
    }
    {
        auto& t = *tabs.emplace_back(std::make_unique<ui::Pill>("Forum", ui::Pill::Look::chan));
        ui::momentary(t);
        t.onClick = [this] { selectTab(5); };
        addAndMakeVisible(t);
    }
    forumPage = std::make_unique<ui::ForumPage>(false);
    forumPage->onShare = [this](bool) { forumShare(); };
    forumPage->onReload = [this] { forumRefresh(); };
    forumPage->onInstall = [this](int id, juce::String t, bool) { forumInstall(id, t); };
    forumPage->onDelete = [this](int id, juce::String t) { forumDelete(id, t); };
    forumPage->call = [this](const juce::String& p, const juce::var& b, std::function<void(int, juce::var)> done) { account->call(p, b, done); };
    forumPage->onError = [this](const juce::String& m) { dialog("Forum", m, { "OK" }); };
    forumPage->heading.setVisible(false);  // the window's own heading says what this forum holds
    forumPage->sub.setVisible(false);
    forumPage->shareBtn.setButtonText("Partager");
    addChildComponent(*forumPage);
    vx::Account::installCrashHandler();
    account = std::make_unique<vx::Account>(*props);
    account->sendCrash("core");
    account->onChange = [this] { applyAccount(); };
    account->onMessage = [this](const juce::String& m) { dialog("Compte Visxeur", m, { "OK" }); };
    ui::momentary(accountBtn);
    accountBtn.onClick = [this] { accountMenu(); };
    addAndMakeVisible(accountBtn);
    ui::momentary(restartBtn);
    restartBtn.setButtonText(tx("Redémarrer l'Explorateur"));
    restartBtn.setTooltip(tx("Relance la barre des tâches pour afficher les mods marqués « Explorateur à redémarrer »"));
    restartBtn.onClick = [this]
    {
        restartBtn.setButtonText(tx("…"));
        juce::Component::SafePointer<MainComponent> self(this);
        juce::Thread::launch([self]
        {
            vm::restartExplorer();
            juce::MessageManager::callAsync([self] { if (self != nullptr) { self->needRestart = false; self->refresh(); } });
        });
    };
    addAndMakeVisible(restartBtn);
    ui::momentary(undoBtn);
    undoBtn.setButtonText(tx("Tout annuler"));
    undoBtn.setTooltip(tx("Coupe tous les mods et remet les réglages d'avant"));
    undoBtn.onClick = [this]
    {
        dialog(tx("Tout annuler"), tx("Tous les mods activés par VX Core vont être coupés, et tes réglages d'avant remis."),
               { tx("Tout annuler"), "Garder" }, [this](int r, const juce::StringArray&) { if (r == 1) undoAll(); });
    };
    addAndMakeVisible(undoBtn);
    ui::momentary(styleBtn);
    styleBtn.setButtonText(tx("Style"));
    styleBtn.setTooltip(tx("Couleur du dock et de la barre du haut, et effet loupe"));
    styleBtn.onClick = [this] { styleMenu(); };
    addAndMakeVisible(styleBtn);

    minBtn.setTooltip(tx("Réduire"));
    minBtn.onClick = [this] { if (auto* w = getPeer()) w->setMinimised(true); };
    maxBtn.setTooltip("Agrandir");
    maxBtn.onClick = [this] { toggleMaximise(); };
    closeBtn.setTooltip(tx("Fermer la fenêtre (VX Core reste près de l'horloge)"));
    closeBtn.onClick = [this] { hideToTray(); };
    for (auto* b : { &minBtn, &maxBtn, &closeBtn }) addAndMakeVisible(b);

    list = std::make_unique<ui::ModList>();
    listView.setViewedComponent(list.get(), false);
    listView.setScrollBarsShown(true, false);
    listView.setScrollBarThickness(6);
    addAndMakeVisible(listView);

    // Leftover of the last in-app update (Windows lets a running exe be renamed, not deleted)
    const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe").deleteFile();
    ui::startMenuEntry("VX Core (Visxeur)");
   #if JUCE_WINDOWS
    juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)  // the 0.1.0 entry, from before the rename
        .getChildFile("Microsoft\\Windows\\Start Menu\\Programs\\VX Mods (Visxeur).lnk").deleteFile();
   #endif
    ui::momentary(updateBtn);
    updateBtn.setTooltip(tx("Rechercher une mise à jour"));
    updateBtn.onClick = [this] { if (updateUrl.isNotEmpty()) downloadUpdate(updateUrl, updateVersion); else checkUpdate(true); };
    addAndMakeVisible(updateBtn);
    checkUpdate(false);
    updateTimer.startTimer(3 * 60 * 60 * 1000);  // the apps stay open for days in the tray

    struct Tray : juce::SystemTrayIconComponent
    {
        explicit Tray(MainComponent& m) : owner(m) {}
        void mouseDown(const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) owner.trayMenu(); else owner.showWindow(); }
        MainComponent& owner;
    };
    tray = std::make_unique<Tray>(*this);
    tray->setIconImage(logo, logo);
    tray->setIconTooltip("VX Core");
    selectTab(0);
    clock.show(modOn("clock"));
    style = juce::jlimit(0, 5, props->getIntValue("style", 0));
    loupe = juce::jlimit(0, 2, props->getIntValue("loupe", 2));
    dockSize = juce::jlimit(0, 2, props->getIntValue("size", 1));
    custom = juce::Colour((juce::uint32) props->getValue("custom", "4294917530").getLargeIntValue()).withAlpha(1.0f);
    applyAccount();
    topbar.setAccent(styleA(), styleB());
    topbar.show(modOn("topbar"));
    clockTick();
    timerCallback();
    startTimer(5000);  // only checks that Explorer was not restarted; the taskbar itself is redone on Explorer's own events
}

MainComponent::~MainComponent()
{
    vm::watchTaskbar({});
    vm::taskbarLayout(false, false, false);  // icons and the taskbar go back to Windows' own look when the app quits
    props->saveIfNeeded();
}

void MainComponent::timerCallback()
{
    if (!getTopLevelComponent()->isVisible() && ++trimCount % 12 == 1) vm::trimMemory();  // hidden in the tray: memory goes back to Windows about once a minute
    const bool needed = modOn("center") || modOn("clear") || modOn("floating");
    vm::watchTaskbar(needed ? std::function<void()>([this] { relayout.startTimer(150); }) : std::function<void()>());
}

void MainComponent::applyTaskbar()
{
    dock = vm::taskbarLayout(modOn("center"), modOn("clear"), modOn("floating"), dockSize);
    sprites.clear();
    icons = {};
    grow.assign(dock.buttons.size(), 0.0f);
    goal = grow;
    bounceAt.assign(dock.buttons.size(), -1e9);
    if (liftShown) { lift.hide(); liftShown = false; }
    if (!dock.on) glass.hide();
    else { drawGlass(); grabIcons.startTimer(250); }  // the icons are copied once Explorer has redrawn them
    updateMouse();
}

// The mouse is only looked at while the dock or the top bar needs it
void MainComponent::updateMouse()
{
    if (dock.on || modOn("topbar")) { if (!mouse.isTimerRunning()) mouse.startTimer(80); }
    else mouse.stopTimer();
}

// Feathered edge, so the copy of an icon melts into the glass instead of showing a square
static void feather(juce::Image& sp)
{
    const int n = sp.getWidth();
    juce::Image::BitmapData d(sp, juce::Image::BitmapData::readWrite);
    const float c = juce::jmax(1.0f, (n - 1) * 0.5f);
    for (int y = 0; y < n; ++y)
    {
        auto* row = reinterpret_cast<juce::PixelARGB*>(d.getLinePointer(y));
        for (int x = 0; x < n; ++x)
        {
            const float dx = std::abs(x - c) / c, dy = std::abs(y - c) / c;
            const float dd = 0.65f * juce::jmax(dx, dy) + 0.35f * std::sqrt(dx * dx + dy * dy);
            row[x].multiplyAlpha(juce::jlimit(0.0f, 1.0f, (1.05f - dd) / 0.2f));
        }
    }
}

void MainComponent::takeIcons()
{
    if (!dock.on) return;
    int x = 0, y = 0;
    if (vm::cursor(x, y) && x >= dock.x && x < dock.x + dock.w && y >= dock.y - 20 && y < dock.y + dock.h)
    {
        grabIcons.startTimer(500);  // the mouse is on the bar: Windows' own highlight would be copied too
        return;
    }
    iconsX = dock.x;
    iconsY = dock.iconY - dock.h / 2;
    icons = Layered::grab(iconsX, iconsY, dock.w, dock.h);
    sprites.clear();
    for (auto [a, b] : dock.buttons)
    {
        const int side = juce::jmax(8, juce::jmin(b - a, dock.h) * 22 / 25);  // just the icon
        juce::Image sp(juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
        {
            juce::Graphics p(sp);
            p.drawImageAt(icons, -((a + b) / 2 - side / 2 - iconsX), -(dock.h / 2 - side / 2));
        }
        feather(sp);
        sprites.push_back(std::move(sp));
    }
}

void MainComponent::mouseTick()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    // A game in full screen: everything out of the way, and only a slow check until it is gone
    if (glassHidden || !dock.on || ++slowTicks % 12 == 0)
    {
        const bool fs = vm::fullscreenApp();
        if (fs != glassHidden)
        {
            glassHidden = fs;
            if (fs) { glass.hide(); lift.hide(); liftShown = false; }
            else drawGlass();
            topbar.setHidden(fs);
        }
        else if (!fs) { glass.raise(); lift.raise(); topbar.raise(); }  // back above the taskbar if it was clicked
    }
    if (glassHidden || !dock.on) { setRate(1000); return; }
    // Auto-hidden taskbar: the glass goes with it, and the layout is redone once it is fully back up
    if (modOn("autohide") && vm::taskbarShown() == tucked)
    {
        tucked = !tucked;
        if (tucked) { glass.hide(); lift.hide(); liftShown = false; }
        else applyTaskbar();
    }
    if (tucked) { setRate(80); return; }

    int cx = 0, cy = 0;
    const bool got = vm::cursor(cx, cy);
    const bool band = got && cx >= dock.x - 30 && cx < dock.x + dock.w + 30 && cy >= dock.y - 10 && cy < dock.y + dock.h + 4;
    const bool down = vm::leftButton();
    const size_t n = dock.buttons.size();
    const bool ready = sprites.size() == n && icons.isValid();
    int over = -1;
    for (size_t i = 0; i < n; ++i)
    {
        const auto [a, b] = dock.buttons[i];
        const float d = (cx - (a + b) * 0.5f) / (1.1f * juce::jmax(1, b - a));  // a smooth wave: the app under the mouse most, its neighbours less
        goal[i] = band && ready && loupe > 0 ? std::exp(-d * d) : 0.0f;
        if (band && cx >= a && cx < b) over = (int) i;
    }
    if (down && !wasDown && over >= 0 && ready) bounceAt[(size_t) over] = now;  // a click: the icon jumps
    wasDown = down;

    const double dt = lastFrame > 0 ? juce::jmin(60.0, now - lastFrame) : 16.0;
    lastFrame = now;
    const float k = 1.0f - std::exp((float) -dt / 65.0f);
    bool moving = false, bouncing = false, any = false;
    for (size_t i = 0; i < n; ++i)
    {
        const float d = goal[i] - grow[i];
        if (std::abs(d) < 0.004f) grow[i] = goal[i]; else { grow[i] += d * k; moving = true; }
        any = any || grow[i] > 0;
        bouncing = bouncing || now - bounceAt[i] < 520;
    }
    if (moving || bouncing || (any && !liftShown)) drawLift(now);
    else if (!any && liftShown)
    {
        lift.hide();
        liftShown = false;
        grabIcons.startTimer(400);  // the mouse left: take a fresh copy of the icons (badges, new apps)
    }
    setRate(moving || bouncing ? 16 : band ? 40 : 80);
}

void MainComponent::drawGlass()
{
    if (!dock.on || glassHidden || tucked) return;
    if (modOn("clear")) { glass.hide(); return; }
    const int pad = 4;
    const int left = juce::jmin(dock.x, dock.tw > 0 ? dock.tx : dock.x) - pad, top = juce::jmin(dock.y, dock.tw > 0 ? dock.ty : dock.y) - pad;
    const int right = juce::jmax(dock.x + dock.w, dock.tw > 0 ? dock.tx + dock.tw : 0) + pad, bottom = juce::jmax(dock.y + dock.h, dock.ty + dock.th) + pad;
    juce::Image img(juce::Image::ARGB, right - left, bottom - top, true, juce::SoftwareImageType());
    juce::Graphics g(img);
    auto island = [&](int x, int y, int w, int h)
    {
        // Liquid glass: bright rim fading downwards, a sheen on the upper half, a faint inner light at the bottom
        const juce::Rectangle<float> pill((float) (x - left), (float) (y - top), (float) w, (float) h);
        juce::Path shape;
        shape.addRoundedRectangle(pill.reduced(0.5f), pill.getHeight() * 0.5f);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.6f), 0, pill.getY(), juce::Colours::white.withAlpha(0.08f), 0, pill.getBottom(), false));
        g.strokePath(shape, juce::PathStrokeType(1.3f));
        // the style's colours run along the rim, faint, from one end to the other
        g.setGradientFill(juce::ColourGradient(styleA().withAlpha(0.45f), pill.getX(), 0, styleB().withAlpha(0.45f), pill.getRight(), 0, false));
        g.strokePath(shape, juce::PathStrokeType(1.0f));
        juce::Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(shape);
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.16f), 0, pill.getY(), juce::Colours::white.withAlpha(0.0f), 0, pill.getCentreY(), false));
        g.fillRect(pill.withHeight(pill.getHeight() * 0.5f));
        g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.0f), 0, pill.getBottom() - 8, juce::Colours::white.withAlpha(0.07f), 0, pill.getBottom(), false));
        g.fillRect(pill.withTop(pill.getBottom() - 8));
    };
    island(dock.x, dock.y, dock.w, dock.h);
    if (dock.tw > 0) island(dock.tx, dock.ty, dock.tw, dock.th);
    // a small dot under each open app, as on macOS, in the style's colours from left to right
    const float dot = juce::jmax(3.0f, dock.h * 0.11f);
    for (auto [a, b] : dock.buttons)
    {
        const float t = dock.w > 0 ? (float) ((a + b) / 2 - dock.x) / (float) dock.w : 0.5f;
        g.setColour(styleA().interpolatedWith(styleB(), t));
        g.fillEllipse((a + b) * 0.5f - left - dot / 2, (float) (dock.y + dock.h - top) - dot * 1.2f, dot, dot);
    }
    glass.show(img, left, top);
}

// The icons under the mouse rise and grow; a click makes one jump. Only this small strip is redrawn, and only while something moves.
void MainComponent::drawLift(double now)
{
    if (!dock.on || glassHidden || sprites.size() != dock.buttons.size() || !icons.isValid()) return;
    const int pad = 14, room = 34;
    const int x0 = dock.x - pad, y0 = dock.y - room;
    if (liftImg.getWidth() != dock.w + 2 * pad || liftImg.getHeight() != dock.h + room + 10)
        liftImg = juce::Image(juce::Image::ARGB, dock.w + 2 * pad, dock.h + room + 10, true, juce::SoftwareImageType());
    else liftImg.clear(liftImg.getBounds());
    auto& img = liftImg;
    juce::Graphics g(img);
    bool any = false;
    for (size_t i = 0; i < dock.buttons.size(); ++i)
    {
        const float k = grow[i];
        const double u = (now - bounceAt[i]) / 520.0;
        const auto& sp = sprites[i];
        const float side = (float) sp.getWidth();
        const float jump = u >= 0 && u < 1 ? (float) (side * 0.34 * (1 - u) * std::abs(std::sin(u * 6.2832))) : 0.0f;
        if (k <= 0 && jump <= 0) continue;
        any = true;
        const auto [a, b] = dock.buttons[i];
        const float cx = (a + b) * 0.5f - x0, base = iconsY + icons.getHeight() * 0.5f - y0;
        const float amp = loupe == 1 ? 0.22f : 0.45f;
        const float s = side * (1.0f + amp * k), lift = side * 0.44f * amp * k + jump;
        if (jump > 1.5f)  // the real icon is uncovered below the jumping copy: fill its place with the bar colour next to it
        {
            g.setColour(icons.getPixelAt(juce::jlimit(0, icons.getWidth() - 1, a - iconsX + 2), icons.getHeight() / 2));
            g.fillRoundedRectangle(cx - side * 0.5f, base - side * 0.5f, side, side, side * 0.25f);
        }
        g.setColour(juce::Colours::black.withAlpha(0.28f * juce::jmax(k, jump > 0 ? 0.6f : 0.0f)));
        g.fillEllipse(cx - s * 0.4f, base + side * 0.42f, s * 0.8f, s * 0.2f);
        g.setOpacity(1.0f);  // drawImage takes the opacity of the current colour: the shadow's would make the icon see-through
        g.drawImage(sp, juce::Rectangle<float>(cx - s * 0.5f, base - lift - s * 0.5f, s, s));
    }
    if (any) { lift.show(img, x0, y0); liftShown = true; }
    else if (liftShown) { lift.hide(); liftShown = false; }
}

static const struct { const char* name; juce::uint32 a, b; } styles[] = {
    { "Visxeur", 0xffff3d9a, 0xff2de2e6 }, { "Violet néon", 0xffb44cff, 0xff6a5cff }, { "Océan", 0xff2a7bff, 0xff2de2e6 },
    { "Menthe", 0xff1db954, 0xff9be15d }, { "Blanc", 0xffffffff, 0xffc8c8d0 } };
juce::Colour MainComponent::styleA() const { return style == 5 ? custom : juce::Colour(styles[style].a); }
juce::Colour MainComponent::styleB() const { return style == 5 ? custom.withRotatedHue(0.12f) : juce::Colour(styles[style].b); }

void MainComponent::applyStyle()
{
    props->setValue("style", style);
    props->setValue("loupe", loupe);
    props->setValue("size", dockSize);
    props->setValue("custom", juce::String((juce::int64) custom.getARGB()));
    props->saveIfNeeded();
    topbar.setAccent(styleA(), styleB());
    applyTaskbar();  // the dock's size and its colours
}

void MainComponent::pickColour()
{
    struct Picker : juce::ColourSelector, juce::ChangeListener
    {
        explicit Picker(juce::Colour c) : juce::ColourSelector(juce::ColourSelector::showColourspace | juce::ColourSelector::showColourAtTop)
        {
            setCurrentColour(c, juce::dontSendNotification);
            setSize(300, 300);
            addChangeListener(this);
        }
        void changeListenerCallback(juce::ChangeBroadcaster*) override { if (changed) changed(getCurrentColour()); }
        std::function<void(juce::Colour)> changed;
    };
    auto p = std::make_unique<Picker>(custom);
    juce::Component::SafePointer<MainComponent> self(this);
    p->changed = [self](juce::Colour c)
    {
        if (self == nullptr) return;
        self->style = 5;
        self->custom = c.withAlpha(1.0f);
        self->props->setValue("style", 5);
        self->props->setValue("custom", juce::String((juce::int64) self->custom.getARGB()));
        self->topbar.setAccent(self->styleA(), self->styleB());
        self->drawGlass();  // only the colours: no new layout while the colour is dragged
    };
    juce::CallOutBox::launchAsynchronously(std::move(p), styleBtn.getBounds(), this);
}

// One click: the macOS look the user picked, or Windows' own bar back. Only the taskbar and desktop mods change.
void MainComponent::profile(bool mac)
{
    std::vector<std::pair<const vm::Mod*, bool>> changes;
    for (auto& m : vm::catalog())
    {
        const std::string id = m.id;
        if (mac) { if (id == "center" || id == "floating" || id == "topbar" || id == "nodesktop" || id == "clock") changes.push_back({ &m, true }); }
        else if (m.category <= 1) changes.push_back({ &m, false });
    }
    setMods(changes);
}

void MainComponent::styleMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader(tx("Couleur"));
    for (int i = 0; i < 5; ++i) m.addItem(1 + i, tx(styles[i].name), true, i == style);
    m.addItem(6, tx("Couleur libre…"), true, style == 5);
    m.addSectionHeader(tx("Effet loupe du dock"));
    m.addItem(10, tx("Aucun"), true, loupe == 0);
    m.addItem(11, tx("Doux"), true, loupe == 1);
    m.addItem(12, tx("Fort"), true, loupe == 2);
    m.addSectionHeader(tx("Taille du dock"));
    m.addItem(20, tx("Petit"), true, dockSize == 0);
    m.addItem(21, tx("Normal"), true, dockSize == 1);
    m.addItem(22, tx("Grand"), true, dockSize == 2);
    m.addSectionHeader(tx("Profils en un clic"));
    m.addItem(30, tx("Style macOS (dock, barre du haut, bureau vide, horloge)"));
    m.addItem(31, tx("Windows normal (barre et bureau d'origine)"));
    juce::Component::SafePointer<MainComponent> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&styleBtn), [self](int r)
    {
        if (self == nullptr || r == 0) return;
        if (r == 6) { self->pickColour(); return; }
        if (r >= 30) { self->profile(r == 30); return; }
        if (r <= 5) self->style = r - 1;
        else if (r < 20) self->loupe = r - 10;
        else self->dockSize = r - 20;
        self->applyStyle();
    });
}

void MainComponent::clockTick()
{
    // Woken once a minute, right after the minute changes: nothing runs in between
    clock.tick();
    topbar.tick();
    if (!modOn("clock") && !modOn("topbar")) { minute.stopTimer(); return; }
    const auto now = juce::Time::getCurrentTime();
    minute.startTimer(60000 - (now.getSeconds() * 1000 + now.getMilliseconds()) + 50);
}

void MainComponent::toggle(const vm::Mod& m) { setMods({ { &m, !vm::isOn(m, store) } }); }

void MainComponent::setMods(const std::vector<std::pair<const vm::Mod*, bool>>& changes)
{
    bool ok = true;
    for (auto [m, want] : changes)
    {
        if (vm::isOn(*m, store) == want) continue;
        ok = vm::apply(*m, want, store) && ok;
        needRestart = needRestart || m->restart;
    }
    if (!ok)
        dialog(changes.size() == 1 ? tx(changes[0].first->name) : juce::String("VX Core"),
               tx("Windows a refusé une partie de ce réglage. Rien d'autre n'a été touché."), { "OK" });
    saveStore();
    vm::refreshShell();
    // these live only while the app runs, so it starts with Windows while one of them is on
    setAutostart(modOn("center") || modOn("clear") || modOn("floating") || modOn("clock") || modOn("topbar"));
    clock.show(modOn("clock"));
    topbar.show(modOn("topbar"));
    clockTick();
    timerCallback();
    applyTaskbar();
    refresh();
}

void MainComponent::undoAll()
{
    bool ok = true;
    for (auto& m : vm::catalog()) ok = vm::apply(m, false, store) && ok;
    clock.show(false);
    topbar.show(false);
    minute.stopTimer();
    timerCallback();
    saveStore();
    vm::refreshShell();
    setAutostart(false);
    needRestart = true;
    refresh();
    if (!ok) dialog(tx("Tout annuler"), tx("Windows a refusé de remettre certains réglages. Réessaie après un redémarrage du PC."), { "OK" });
}

void MainComponent::saveStore()
{
    auto* o = new juce::DynamicObject();
    for (auto& [k, v] : store) o->setProperty(juce::Identifier(juce::String(k)), juce::String(v));
    props->setValue("store", juce::JSON::toString(juce::var(o), true));
    props->saveIfNeeded();
}

void MainComponent::selectTab(int index)
{
    tab = index;
    for (size_t i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState((int) i == index, juce::dontSendNotification);
    const bool forum = index == 5;
    listView.setVisible(!forum);
    forumPage->setVisible(forum);
    heading.setText(forum ? juce::String("Forum") : tx(vm::categories[index]), juce::dontSendNotification);
    sub.setText(forum ? tx("Les styles partagés par la communauté : couleur, taille et mods de la barre et du bureau.")
                      : tx("Clique sur un mod pour l'activer. Le couper remet exactement le réglage d'avant."), juce::dontSendNotification);
    if (forum) forumRefresh();
    list->show(index, juce::jmax(300, listView.getWidth() - 10));
    for (auto& c : list->cards)
        c->onToggle = [this, m = &c->mod] { toggle(*m); };
    list->resized();
    refresh();
}

void MainComponent::refresh()
{
    for (auto& c : list->cards) { c->on = vm::isOn(c->mod, store); c->repaint(); }
    restartBtn.setToggleState(needRestart, juce::dontSendNotification);
    restartBtn.setButtonText(tx("Redémarrer l'Explorateur"));
}

void MainComponent::dialog(const juce::String& title, const juce::String& message, const juce::StringArray& buttons,
                           std::function<void(int, const juce::StringArray&)> done,
                           const std::vector<std::pair<juce::String, juce::String>>& fields)
{
    juce::Component::SafePointer<MainComponent> self(this);
    juce::MessageManager::callAsync([self, title, message, buttons, done, fields]
    {
        if (self == nullptr) return;
        auto* d = new ui::GlassDialog(*self, title, message, buttons, fields);
        auto values = d->values;
        self->addAndMakeVisible(d);
        d->enterModalState(true, juce::ModalCallbackFunction::create([done, values](int r) { if (done) done(r, *values); }), true);
        if (!d->editors.empty()) d->editors.front()->grabKeyboardFocus();
        else d->grabKeyboardFocus();
    });
}

// ---------------------------------------------------------------- Account and forum (the same account as the other Visxeur apps)

void MainComponent::applyAccount()
{
    const bool premium = account->premium();
    forumPage->setPremium(premium);
    accountBtn.setButtonText(account->busy() ? tx("Connexion…")
                             : !account->connected() ? juce::String("Se connecter")
                             : account->displayName() + (account->ceo() ? tx(" · CEO") : premium ? tx(" · Premium") : account->booster() ? tx(" · Booster") : tx(" · Basic")));
    accountBtn.setToggleState(premium || account->booster(), juce::dontSendNotification);
    accountBtn.setTint(account->booster() ? ui::violet : juce::Colours::transparentBlack);
    accountBtn.setTooltip(account->connected() ? tx("Mon compte Visxeur (le même que dans les autres applis)")
                                               : tx("Créer un compte ou se connecter (Google ou Discord)"));
}

void MainComponent::accountMenu()
{
    juce::PopupMenu m;
    if (!account->connected())
    {
        m.addItem(1, tx("Se connecter / créer un compte (Google ou Discord)"), !account->busy());
        m.addItem(4, tx("Passer Premium sur le Discord"));
    }
    else
    {
        m.addSectionHeader(account->displayName() + (account->ceo() ? tx(" · CEO, accès complet") : account->premium() ? tx(" · Premium ✓") : account->booster() ? tx(" · Booster ✓") : tx(" · Basic")));
        m.addItem(2, tx("Mon compte (lier Discord, Google)…"));
        if (!account->premium()) m.addItem(4, tx("Passer Premium sur le Discord"));
        m.addItem(3, tx("Actualiser le statut Premium"));
        m.addSeparator();
        m.addItem(5, tx("Se déconnecter"));
    }
    juce::Component::SafePointer<MainComponent> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&accountBtn), [self](int r)
    {
        if (self == nullptr) return;
        auto& a = *self->account;
        if (r == 1) a.login();
        if (r == 2) juce::URL(a.accountUrl()).launchInDefaultBrowser();
        if (r == 3) a.refresh();
        if (r == 4) juce::URL(a.inviteUrl()).launchInDefaultBrowser();
        if (r == 5) a.logout();
    });
}

void MainComponent::askPremium(const juce::String& why)
{
    const bool connected = account->connected();
    dialog("Visxeur Premium",
           why + tx("\n\nPremium : le forum de styles (publier et installer). Il s'obtient sur le Discord Visstick (rôle Premium), "
                    "avec ton Discord lié à ton compte Visxeur. C'est le même compte que dans les autres applis Visxeur."),
           { connected ? tx("Passer Premium") : tx("Se connecter"), "Plus tard" },
           [this, connected](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               if (connected) juce::URL(account->inviteUrl()).launchInDefaultBrowser();
               else account->login();
           });
}

void MainComponent::forumRefresh()
{
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum?app=core&" + forumPage->query(), {}, [self](int st, juce::var r)
    {
        if (self == nullptr) return;
        if (st != 200) { self->forumPage->setStatus(ui::apiError(st, r)); return; }
        self->forumPage->setItems(r["configs"]);
        self->forumPage->setPremium(self->account->premium());
    });
}

// A style: the colours, the loupe, the dock size, and which taskbar and desktop mods are on
void MainComponent::forumShare()
{
    if (!account->premium()) { askPremium(tx("Partager un style sur le forum est réservé au Premium.")); return; }
    dialog(tx("Partager mon style"), tx("Ta couleur, ta taille de dock et tes mods de barre et de bureau partent sur le forum, visibles par tout le monde."),
           { "Publier", "Annuler" },
           [this](int r, const juce::StringArray& v)
           {
               if (r != 1) return;
               if (v[0].trim().isEmpty()) { dialog("Forum", tx("Donne un titre à ton style."), { "OK" }); return; }
               auto* set = new juce::DynamicObject();
               set->setProperty("style", style);
               set->setProperty("loupe", loupe);
               set->setProperty("size", dockSize);
               set->setProperty("custom", (juce::int64) custom.getARGB());
               for (auto& m : vm::catalog())
                   if (m.category <= 1) set->setProperty(juce::Identifier(juce::String("m.") + m.id), vm::isOn(m, store));
               auto* o = new juce::DynamicObject();
               o->setProperty("type", "core");
               o->setProperty("titre", v[0].trim());
               o->setProperty("reglages", juce::var(set));
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum", juce::var(o), [self](int st, juce::var res)
               {
                   if (self == nullptr) return;
                   self->dialog("Forum", st == 200 ? tx("Ton style est en ligne dans le forum.") : ui::apiError(st, res), { "OK" });
                   self->forumRefresh();
               });
           },
           { { "Titre", juce::String() } });
}

// Installing turns mods on and off: only the taskbar and desktop ones, each undoable, and only after a yes
void MainComponent::forumInstall(int id, const juce::String& title)
{
    if (!account->premium()) { askPremium(tx("Installer les styles des autres est réservé au Premium.")); return; }
    juce::Component::SafePointer<MainComponent> self(this);
    account->call("/visxeur/api/forum/" + juce::String(id), {}, [self, title](int st, juce::var res)
    {
        if (self == nullptr) return;
        const auto set = res["reglages"];
        if (st != 200 || res["type"].toString() != "core" || !set.isObject())
        {
            self->dialog("Forum", st != 200 ? ui::apiError(st, res) : tx("Ce n'est pas un style VX Core."), { "OK" });
            return;
        }
        self->dialog(tx("Installer « ") + title + tx(" » ?"),
                     tx("Sa couleur et sa taille de dock remplacent les tiennes, et ses mods de barre et de bureau s'activent ou se coupent. "
                        "« Tout annuler » remet toujours tes réglages Windows d'avant."),
                     { "Installer", "Annuler" },
                     [self, set](int r, const juce::StringArray&)
                     {
                         if (self == nullptr || r != 1) return;
                         auto num = [&](const char* k, int lo, int hi, int def) { return set.hasProperty(k) ? juce::jlimit(lo, hi, (int) set[k]) : def; };
                         self->style = num("style", 0, 5, self->style);
                         self->loupe = num("loupe", 0, 2, self->loupe);
                         self->dockSize = num("size", 0, 2, self->dockSize);
                         if (set.hasProperty("custom")) self->custom = juce::Colour((juce::uint32) (juce::int64) set["custom"]).withAlpha(1.0f);
                         std::vector<std::pair<const vm::Mod*, bool>> changes;
                         for (auto& m : vm::catalog())
                         {
                             const juce::Identifier k(juce::String("m.") + m.id);
                             if (m.category <= 1 && set.hasProperty(k)) changes.push_back({ &m, (bool) set[k] });
                         }
                         self->setMods(changes);
                         self->applyStyle();
                     });
    });
}

void MainComponent::forumDelete(int id, const juce::String& title)
{
    dialog(tx("Supprimer « ") + title + tx(" » ?"), tx("Il disparaît du forum pour tout le monde."), { "Supprimer", "Annuler" },
           [this, id](int r, const juce::StringArray&)
           {
               if (r != 1) return;
               juce::Component::SafePointer<MainComponent> self(this);
               account->call("/visxeur/api/forum/" + juce::String(id) + "/supprimer", juce::var(new juce::DynamicObject()),
                             [self](int st, juce::var res)
                             {
                                 if (self == nullptr) return;
                                 if (st != 200) self->dialog("Forum", ui::apiError(st, res), { "OK" });
                                 self->forumRefresh();
                             });
           });
}

void MainComponent::paint(juce::Graphics& g)
{
    if (aura.isNull() || aura.getWidth() != getWidth() || aura.getHeight() != getHeight())
    {
        aura = juce::Image(juce::Image::RGB, juce::jmax(1, getWidth()), juce::jmax(1, getHeight()), true);
        juce::Graphics a(aura);
        a.fillAll(ui::bg);
        const float w = (float) getWidth(), h = (float) getHeight();
        a.setGradientFill(juce::ColourGradient(ui::cyan.withAlpha(0.08f), w * 0.5f, h * 0.1f, juce::Colours::transparentBlack, w * 0.95f, h * 0.1f, true));
        a.fillAll();
        a.setGradientFill(juce::ColourGradient(ui::magenta.withAlpha(0.09f), w * 0.12f, h * 0.9f, juce::Colours::transparentBlack, w * 0.55f, h * 0.9f, true));
        a.fillAll();
        a.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        a.drawImage(logo, { 20.0f, 13.0f, 32.0f, 32.0f }, juce::RectanglePlacement::centred);
        a.setColour(juce::Colours::white.withAlpha(0.06f));
        a.drawHorizontalLine(kHeader, 0.0f, w);
    }
    g.drawImageAt(aura, 0, 0);
}

void MainComponent::resized()
{
    const int w = getWidth();
    brand.setBounds(60, 0, 110, kHeader);
    int x = 170;
    for (auto& t : tabs)
    {
        const int tw = (int) ui::font(13.0f, true).getStringWidthFloat(t->getButtonText()) + 34;
        t->setBounds(x, 11, tw, 38);
        x += tw + 6;
    }
    closeBtn.setBounds(w - 46, 0, 46, 34);
    maxBtn.setBounds(w - 92, 0, 46, 34);
    minBtn.setBounds(w - 138, 0, 46, 34);
    updateBtn.setBounds(w - 138 - 16 - 42, 11, 42, 38);

    auto body = getLocalBounds().withTrimmedTop(kHeader + 18).reduced(28, 0).withTrimmedBottom(22);
    auto head = body.removeFromTop(64).withTrimmedLeft(4);
    auto actions = head.removeFromRight(620).withSizeKeepingCentre(620, 38);  // next to the heading: the header is full with six tabs
    restartBtn.setBounds(actions.removeFromRight(210));
    actions.removeFromRight(10);
    undoBtn.setBounds(actions.removeFromRight(130));
    actions.removeFromRight(10);
    styleBtn.setBounds(actions.removeFromRight(90));
    actions.removeFromRight(10);
    accountBtn.setBounds(actions.removeFromRight(160));
    heading.setBounds(head.removeFromTop(34));
    sub.setBounds(head.removeFromTop(22));
    body.removeFromTop(8);
    listView.setBounds(body);
    forumPage->setBounds(body);
    list->show(tab, juce::jmax(300, body.getWidth() - 10));
    for (auto& c : list->cards)
        c->onToggle = [this, m = &c->mod] { toggle(*m); };
    list->resized();
    refresh();
}

void MainComponent::toggleMaximise()
{
    auto* window = getTopLevelComponent();
    if (maximised) window->setBounds(restoreBounds);
    else
    {
        restoreBounds = window->getBounds();
        if (auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(restoreBounds)) window->setBounds(d->userArea);
    }
    maximised = !maximised;
    maxBtn.maximised = maximised;
    maxBtn.setTooltip(maximised ? "Restaurer" : "Agrandir");
    maxBtn.repaint();
}

void MainComponent::mouseDown(const juce::MouseEvent& e)
{
    dragging = e.y < kHeader && !maximised;
    if (dragging) dragger.startDraggingComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()));
}

void MainComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging) dragger.dragComponent(getTopLevelComponent(), e.getEventRelativeTo(getTopLevelComponent()), nullptr);
}

void MainComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.y < kHeader) toggleMaximise();
}

// ---------------------------------------------------------------- Tray icon

void MainComponent::hideToTray()
{
    getTopLevelComponent()->setVisible(false);
    vm::trimMemory();
    if (!toldTray && tray != nullptr)
    {
        toldTray = true;
        tray->showInfoBubble("VX Core", tx("VX Core reste ici. Tes mods restent actifs même si tu quittes, sauf ceux du Bureau et les icônes centrées."));
    }
}

void MainComponent::showWindow()
{
    auto* w = getTopLevelComponent();
    w->setVisible(true);
    if (auto* p = w->getPeer()) p->setMinimised(false);
    w->toFront(true);
}

void MainComponent::trayMenu()
{
    juce::PopupMenu m;
    m.addItem(1, tx("Ouvrir VX Core"));
    m.addItem(2, tx("Redémarrer l'Explorateur"));
    m.addSeparator();
    m.addItem(3, "Quitter");
    juce::Process::makeForegroundProcess();
    m.showMenuAsync(juce::PopupMenu::Options(), [this](int r)
    {
        if (r == 1) showWindow();
        if (r == 2) restartBtn.onClick();
        if (r == 3) juce::JUCEApplication::getInstance()->systemRequestedQuit();
    });
}

// ---------------------------------------------------------------- In-app update (GitHub releases tagged mods-v…, published by the CI)

static int versionKey(const juce::String& v)
{
    const auto p = juce::StringArray::fromTokens(v.fromLastOccurrenceOf("v", false, true), ".", "");
    return p[0].getIntValue() * 1000000 + p[1].getIntValue() * 1000 + p[2].getIntValue();
}

void MainComponent::checkUpdate(bool manual)
{
    if (updateBusy) return;
    updateBusy = true;
    updateBtn.setButtonText(tx("…"));
    juce::Component::SafePointer<MainComponent> self(this);
    juce::Thread::launch([self, manual]
    {
        int st = 0;
        auto in = juce::URL("https://api.github.com/repos/visstickccb/graphify/releases?per_page=40")
                      .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                             .withExtraHeaders("User-Agent: VXCore\r\nAccept: application/vnd.github+json")
                                             .withConnectionTimeoutMs(10000)
                                             .withStatusCode(&st));
        const auto rels = in != nullptr && st == 200 ? juce::JSON::parse(in->readEntireStreamAsString()) : juce::var();
        juce::String tag, url;
        const bool reached = rels.isArray();
        if (auto* a = rels.getArray())
            for (auto& r : *a)
            {
                const auto t = r["tag_name"].toString();
                if (!t.startsWith("mods-v") || (bool) r["draft"] || (bool) r["prerelease"] || versionKey(t) <= versionKey(tag)) continue;
                if (auto* assets = r["assets"].getArray())
                    for (auto& f : *assets)
                        if (f["name"].toString().endsWithIgnoreCase(".exe")) { tag = t; url = f["browser_download_url"].toString(); }
            }
        juce::MessageManager::callAsync([self, manual, tag, url, reached]
        {
            if (self == nullptr) return;
            auto& m = *self;
            m.updateBusy = false;
            m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
            const auto mine = juce::JUCEApplication::getInstance()->getApplicationVersion();
            const bool newer = url.isNotEmpty() && versionKey(tag) > versionKey(mine);
            m.updateUrl = newer ? url : juce::String();
            m.updateVersion = newer ? tag.fromLastOccurrenceOf("v", false, true) : juce::String();
            m.updateBtn.setToggleState(newer, juce::dontSendNotification);
            m.updateBtn.setTooltip(newer ? tx("Version ") + m.updateVersion + tx(" disponible : clique pour l'installer") : tx("Rechercher une mise à jour"));
            if (newer && manual) m.downloadUpdate(url, m.updateVersion);
            else if (newer) ui::tellUpdate(m, m.tray.get(), *m.props, "VX Core", m.updateVersion, [&m, url] { m.downloadUpdate(url, m.updateVersion); });
            else if (manual)
                m.dialog(tx("Mise à jour"), !reached ? tx("Impossible de joindre GitHub, vérifie ta connexion.")
                                                     : tx("Tu as déjà la dernière version (") + mine + ").", { "OK" });
        });
    });
}

void MainComponent::downloadUpdate(const juce::String& url, const juce::String& version)
{
    // Trust boundary: only this repository's release files
    if (!url.startsWith("https://github.com/visstickccb/graphify/releases/download/mods-v")) return;
    dialog(tx("Mise à jour ") + version, tx("VX Core ") + version + tx(" va être téléchargé puis l'appli redémarre toute seule. Tes mods restent actifs."),
           { tx("Mettre à jour"), "Plus tard" },
           [this, url](int r, const juce::StringArray&)
           {
               if (r != 1 || updateBusy) return;
               updateBusy = true;
               updateBtn.setButtonText(tx("…"));
               juce::Component::SafePointer<MainComponent> self(this);
               juce::Thread::launch([self, url]
               {
                   const auto me = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
                   const auto fresh = me.getSiblingFile(me.getFileNameWithoutExtension() + ".new.exe");
                   fresh.deleteFile();
                   int st = 0;
                   bool ok = false;
                   if (auto in = juce::URL(url).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                                                                     .withExtraHeaders("User-Agent: VXCore").withConnectionTimeoutMs(15000).withStatusCode(&st)))
                       if (auto out = fresh.createOutputStream())
                       {
                           ok = st == 200 && out->writeFromInputStream(*in, -1) > 1000000;
                           out->flush();
                           ok = ok && out->getStatus().wasOk();
                       }
                   juce::MemoryBlock head;
                   ok = ok && fresh.loadFileAsData(head) && head.getSize() > 1000000 && head[0] == 'M' && head[1] == 'Z';  // a real Windows exe
                   juce::MessageManager::callAsync([self, ok, me, fresh]
                   {
                       if (self == nullptr) return;
                       auto& m = *self;
                       m.updateBusy = false;
                       m.updateBtn.setButtonText(juce::String::fromUTF8("↻"));
                       const auto old = me.getSiblingFile(me.getFileNameWithoutExtension() + ".old.exe");
                       old.deleteFile();
                       if (ok && me.moveFileTo(old))
                       {
                           if (fresh.moveFileTo(me))
                           {
                               m.saveStore();
                               if (me.startAsProcess("--updated")) { juce::JUCEApplication::getInstance()->systemRequestedQuit(); return; }
                           }
                           else old.moveFileTo(me);
                       }
                       fresh.deleteFile();
                       m.dialog(tx("Mise à jour"), tx("La mise à jour n'a pas pu s'installer (connexion ou dossier protégé). "
                                                      "Réessaie, ou télécharge-la sur github.com/visstickccb/graphify/releases."), { "OK" });
                   });
               });
           });
}
