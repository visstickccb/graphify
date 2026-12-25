#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Lang.h"

namespace vx {

// Visxeur account on the site (worker visstick-communaute, routes /visxeur/api/...).
// Login: the app asks for a device code, opens /visxeur?code=... in the browser, then polls until the page validates it
// and hands back a token. Premium = Discord role, checked by the site; the app asks again on its own (timerCallback).
// shortcut: the Premium flag lives on the client, so a patched exe can unlock it; move features server-side if that matters.
class Account : private juce::Timer, private juce::FocusChangeListener
{
public:
    static constexpr const char* site = "https://visstick-communaute.visstickcb.workers.dev";
    static juce::String base()
    {
       #if JUCE_LINUX  // tests only: the site's code running on this machine
        if (const auto here = juce::SystemStats::getEnvironmentVariable("VX_SITE", {}); here.isNotEmpty()) return here;
       #endif
        return site;
    }
    static constexpr const char* defaultInvite = "https://discord.gg/G4hnhakaYt";
    static juce::String address() { return juce::String(defaultInvite).fromFirstOccurrenceOf("://", false, false); }  // as written on a picture

    explicit Account(juce::PropertiesFile& p) : props(p)
    {
        token = props.getValue("vxToken");
        name = props.getValue("vxName");
        prem = props.getBoolValue("vxPremium", false);
        ceoFlag = props.getBoolValue("vxCeo", false);  // last known state, so Premium still works offline
        boosterFlag = props.getBoolValue("vxBooster", false);
        staffFlag = props.getBoolValue("vxStaff", false);
        streamerFlag = props.getBoolValue("vxStreamer", false);
        colourMax = props.getIntValue("vxColours", 150);
        trialEnd = props.getValue("vxTrialEnd").getLargeIntValue();
        invite = props.getValue("vxInvite", defaultInvite);
       #if JUCE_LINUX  // screenshots of the account window on the build here: wait, basic (no Discord), free, booster, premium, streamer, staff or ceo
        if (const auto fake = juce::SystemStats::getEnvironmentVariable("VX_FAKE_ACCOUNT", {}); fake.isNotEmpty())
        {
            loggingIn = fake == "wait";
            deviceCode = loggingIn ? "K7QM42XH" : "";
            deviceEnd = juce::Time::currentTimeMillis() + 581000;
            token = loggingIn ? "" : "fake";
            name = "Visstick";
            discord = fake == "basic" ? "" : "visstick";
            prem = fake == "premium" || fake == "staff" || fake == "streamer";
            staffFlag = fake == "staff";
            streamerFlag = fake == "streamer";
            colourMax = streamerFlag ? 120 : 150;
            ceoFlag = fake == "ceo";
            boosterFlag = fake == "booster";
            answered = true;
            return;
        }
       #endif
        juce::Desktop::getInstance().addFocusChangeListener(this);
        startTimer(kClosed);
        if (token.isNotEmpty()) refresh();
    }

    ~Account() override
    {
        stopTimer();
        juce::Desktop::getInstance().removeFocusChangeListener(this);
        quit = true;
        wake.signal();
        pool.removeAllJobs(true, 20000);
    }

    bool connected() const { return token.isNotEmpty(); }
    // The 2 h trial ends on time even offline (prem is only the site's last answer)
    bool premium() const { return connected() && (ceoFlag || (prem && (trialEnd == 0 || juce::Time::currentTimeMillis() < trialEnd))); }
    bool ceo() const { return connected() && ceoFlag; }
    // As the site says it: "ceo" (Creator), "staff", "streamer", "premium", "booster" or "basic", for ui::gradeOf
    juce::String grade() const { return ceo() ? "ceo" : premium() ? (staffFlag ? "staff" : streamerFlag ? "streamer" : "premium") : booster() ? "booster" : "basic"; }
    bool booster() const { return connected() && boosterFlag && !premium(); }  // the site already sends booster=false for Premium
    // What is kept for some grades. 0: everyone, 1: Boosters and Premium, 2: Premium (Streamer, Staff and Creator have it all)
    bool opens(int tier) const { return tier == 0 || premium() || (tier == 1 && booster()); }
    // How far saturation and vibrance go in VX Optic. With Premium open, the site says: 150 Premium, Staff and Creator, 120 Streamer
    float colours() const { return premium() ? (float) colourMax : booster() ? 62.0f : 50.0f; }
    bool busy() const { return loggingIn; }
    bool known() const { return answered; }            // the site has answered since the app started
    bool google() const { return googleOn; }           // the site offers Google (known once asked, signed out)
    juce::int64 trialLeft() const { return trialEnd == 0 ? 0 : juce::jmax((juce::int64) 0, trialEnd - juce::Time::currentTimeMillis()); }
    juce::String code() const { return deviceCode; }  // while signing in: the code the page shows too
    int codeSeconds() const { return (int) juce::jmax((juce::int64) 0, (deviceEnd - juce::Time::currentTimeMillis()) / 1000); }
    void reopen() const { if (deviceLink.isNotEmpty()) juce::URL(deviceLink).launchInDefaultBrowser(); }
    void cancelLogin() { cancelled = true; wake.signal(); }
    juce::String displayName() const { return name.isNotEmpty() ? name : juce::String(vxlang::tx("Mon compte")); }
    juce::String discordName() const { return discord; }
    juce::String inviteUrl() const { return invite; }
    juce::String accountUrl() const { return base() + "/visxeur"; }

    std::function<void()> onChange;                       // message thread
    std::function<void(const juce::String&)> onMessage;  // message thread, for errors and hints

    // via: "discord" or "google", so the page goes straight there
    void login(const juce::String& via = {})
    {
        if (loggingIn) return;
        loggingIn = true;
        cancelled = false;
        changed();
        pool.addJob([this, via]
        {
            int st = 0;
            const auto r = http("/visxeur/api/appareil", true, {}, st);
            const auto code = r["code"].toString(), link = r["lien"].toString() + (via.isNotEmpty() ? "&via=" + via : juce::String());
            if (code.isEmpty() || !link.startsWith(base()))
                return post([](Account& a) { a.loginOver(); a.say(vxlang::tx("Site Visxeur injoignable, vérifie ta connexion.")); });
            post([link, code](Account& a)
            {
                a.deviceCode = code;
                a.deviceLink = link;
                a.deviceEnd = juce::Time::currentTimeMillis() + 10 * 60 * 1000;
                a.reopen();
            });
            for (int i = 0; i < 300 && !quit; ++i)  // the code lives 10 minutes
            {
                wake.wait(2000);
                if (quit) return;
                if (cancelled) return post([](Account& a) { a.loginOver(); });
                const auto p = http("/visxeur/api/appareil/" + code, false, {}, st);
                const auto t = p["jeton"].toString();
                if (t.length() == 64 && t.containsOnly("0123456789abcdef"))
                    return post([t](Account& a) { a.setToken(t); a.loginOver(); a.refresh(); });
                if (st == 404) break;
            }
            post([](Account& a) { a.loginOver(); a.say(vxlang::tx("Connexion expirée : relance-la.")); });
        });
    }

    void logout()
    {
        const auto t = token;
        pool.addJob([t] { int st = 0; http("/visxeur/api/deconnexion", true, t, st); });
        setToken({});
        name = discord = {};
        prem = ceoFlag = boosterFlag = staffFlag = streamerFlag = false;
        trialEnd = 0;
        save();
        changed();
    }

    void refresh()
    {
        const auto t = token;
        asked = juce::Time::getMillisecondCounter();
        startTimer(windowOpen() ? kOpen : kClosed);
        pool.addJob([this, t]
        {
            int st = 0;
            const auto r = http("/visxeur/api/moi", false, t, st);
            post([r, st, t](Account& a)
            {
                if (a.token != t) return;  // logged out meanwhile
                if (t.isEmpty()) { a.googleOn = (bool) r["google"]; return a.changed(); }  // signed out: which sign-ins the site offers
                if (st == 200 && r["connecte"].isBool() && !(bool) r["connecte"])
                {
                    a.logout();  // token revoked on the site
                    return;
                }
                if (st != 200 || !r.isObject()) return;  // offline: keep the last known state
                const auto before = a.state();
                a.name = r["nom"].toString();
                a.discord = r["discord"].toString();
                a.prem = (bool) r["premium"];
                a.ceoFlag = (bool) r["ceo"];
                a.boosterFlag = (bool) r["booster"];
                a.staffFlag = (bool) r["staff"];
                a.streamerFlag = (bool) r["streamer"];
                a.answered = true;
                a.colourMax = juce::jlimit(50, 150, (int) r["couleurs"]);
                a.trialEnd = r["essai_fin"].isVoid() ? 0 : (juce::int64) r["essai_fin"];
                // Ask again right when the trial ends, so Premium goes away then and not up to 10 min later
                const auto left = a.trialEnd - juce::Time::currentTimeMillis();
                if (left > 0 && left < a.getTimerInterval()) a.startTimer((int) left + 2000);
                if (r["invitation"].toString().startsWith("https://")) a.invite = r["invitation"].toString();
                if (a.state() == before) return;  // asked every minute: nothing to write or draw again
                a.save();
                a.changed();
            });
        });
    }

    // Any site API call (forum...): body = null for GET. done(status, json) runs on the message thread.
    // Crash report: the handler writes it while the app dies, the next launch sends it to the site
    static juce::File crashFile()
    {
        return juce::File::getSpecialLocation(juce::File::tempDirectory)
            .getChildFile(juce::JUCEApplication::getInstance()->getApplicationName() + " crash.txt");
    }
    static void installCrashHandler()
    {
        juce::SystemStats::setApplicationCrashHandler([](void*)
        {
            crashFile().replaceWithText(juce::SystemStats::getOperatingSystemName() + "\n" + juce::SystemStats::getStackBacktrace());
        });
    }
    void sendCrash(const juce::String& app)
    {
        const auto f = crashFile();
        if (!f.existsAsFile()) return;
        auto* o = new juce::DynamicObject();
        o->setProperty("app", app);
        o->setProperty("version", juce::JUCEApplication::getInstance()->getApplicationVersion());
        o->setProperty("texte", f.loadFileAsString().substring(0, 6000));
        f.deleteFile();
        call("/visxeur/api/crash", juce::var(o), [](int, juce::var) {});
    }

    void call(const juce::String& path, const juce::var& body, std::function<void(int, juce::var)> done)
    {
        const auto t = token;
        const bool isPost = !body.isVoid();
        const auto text = isPost ? juce::JSON::toString(body, true) : juce::String();
        pool.addJob([this, path, t, isPost, text, done]
        {
            int st = 0;
            const auto r = http(path, isPost, t, st, text);
            post([st, r, done](Account&) { done(st, r); });
        });
    }

    // Same with a file as the body
    void upload(const juce::String& path, const juce::MemoryBlock& data, const juce::String& moreHeaders, std::function<void(int, juce::var)> done)
    {
        const auto t = token;
        pool.addJob([this, path, t, data, moreHeaders, done]
        {
            juce::String headers = "X-Visxeur: 1\r\nContent-Type: application/octet-stream\r\nAuthorization: Bearer " + t;
            if (moreHeaders.isNotEmpty()) headers << "\r\n" << moreHeaders;
            int st = 0;
            auto stream = juce::URL::createWithoutParsing(base() + path).withPOSTData(data)
                              .createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inPostData)
                                                     .withExtraHeaders(headers).withConnectionTimeoutMs(120000).withStatusCode(&st));
            const auto r = stream != nullptr ? juce::JSON::parse(stream->readEntireStreamAsString()) : juce::var();
            post([st, r, done](Account&) { done(st, r); });
        });
    }

    // A picture of the site; an invalid image when it can't be had
    void image(const juce::String& path, std::function<void(juce::Image)> done)
    {
        pool.addJob([this, path, done]
        {
            auto stream = juce::URL(base() + path).createInputStream(juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress).withConnectionTimeoutMs(10000));
            auto img = stream != nullptr ? juce::ImageFileFormat::loadFrom(*stream) : juce::Image();
            if (img.isValid()) img = juce::SoftwareImageType().convert(img);  // or it would hold on to the graphics card with the window closed
            post([img, done](Account&) { done(img); });
        });
    }

    static juce::String link(const juce::String& path) { return base() + path; }

private:
    // The grade follows the Discord roles: asked again when the player comes back to the window, every minute while it is open, every 10 min in the tray
    static constexpr int kOpen = 60 * 1000, kClosed = 10 * 60 * 1000;
    void timerCallback() override { if (token.isNotEmpty()) refresh(); }
    void globalFocusChanged(juce::Component* focused) override
    {
        if (focused != nullptr && away && token.isNotEmpty() && juce::Time::getMillisecondCounter() - asked > 5000) refresh();
        away = focused == nullptr;
    }
    static bool windowOpen()
    {
        auto& d = juce::Desktop::getInstance();
        for (int i = d.getNumComponents(); --i >= 0;)
            if (auto* w = dynamic_cast<juce::DocumentWindow*>(d.getComponent(i)); w != nullptr && w->isVisible() && !w->isMinimised()) return true;
        return false;
    }
    juce::String state() const
    {
        juce::StringArray s { name, discord, invite, juce::String(colourMax), juce::String(trialEnd) };
        for (const bool b : { answered, prem, ceoFlag, boosterFlag, staffFlag, streamerFlag }) s.add(b ? "1" : "0");
        return s.joinIntoString("\n");
    }

    static juce::var http(const juce::String& path, bool postMethod, const juce::String& bearer, int& status,
                          const juce::String& body = "{}")
    {
        juce::URL u(base() + path);
        if (postMethod) u = u.withPOSTData(body);
        juce::String headers = "X-Visxeur: 1\r\nContent-Type: application/json";
        if (bearer.isNotEmpty()) headers << "\r\nAuthorization: Bearer " << bearer;
        status = 0;
        auto stream = u.createInputStream(juce::URL::InputStreamOptions(postMethod ? juce::URL::ParameterHandling::inPostData
                                                                                    : juce::URL::ParameterHandling::inAddress)
                                              .withExtraHeaders(headers)
                                              .withConnectionTimeoutMs(10000)
                                              .withStatusCode(&status));
        return stream != nullptr ? juce::JSON::parse(stream->readEntireStreamAsString()) : juce::var();
    }

    // Runs fn on the message thread if the account still exists
    void post(std::function<void(Account&)> fn)
    {
        juce::MessageManager::callAsync([w = self, fn] { if (auto* a = w.get()) fn(*a); });
    }

    void setToken(const juce::String& t) { token = t; save(); }
    void loginOver() { loggingIn = false; deviceCode = deviceLink = {}; changed(); }
    void save()
    {
        props.setValue("vxToken", token);
        props.setValue("vxName", name);
        props.setValue("vxPremium", prem);
        props.setValue("vxCeo", ceoFlag);
        props.setValue("vxBooster", boosterFlag);
        props.setValue("vxStaff", staffFlag);
        props.setValue("vxStreamer", streamerFlag);
        props.setValue("vxColours", colourMax);
        props.setValue("vxTrialEnd", trialEnd);
        props.setValue("vxInvite", invite);
        props.saveIfNeeded();
    }
    void changed() { if (onChange) onChange(); }
    void say(const juce::String& m) { if (onMessage) onMessage(m); }

    juce::PropertiesFile& props;
    JUCE_DECLARE_WEAK_REFERENCEABLE(Account)  // before `self`, which points at it
    juce::String token, name, discord, invite, deviceCode, deviceLink;
    bool prem = false, ceoFlag = false, boosterFlag = false, staffFlag = false, streamerFlag = false, loggingIn = false, answered = false, googleOn = false, away = false;
    juce::uint32 asked = 0;  // when the site was last asked for the grade
    int colourMax = 150;
    juce::int64 deviceEnd = 0;
    juce::int64 trialEnd = 0;  // end of the 2 h Premium trial (ms), 0 when none
    std::atomic<bool> quit { false }, cancelled { false };
    juce::WaitableEvent wake;
    juce::WeakReference<Account> self { this };
    juce::ThreadPool pool { 2 };  // last member: destroyed (and joined) first
};

} // namespace vx
