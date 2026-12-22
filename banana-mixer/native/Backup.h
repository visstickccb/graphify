#pragma once
#include "Account.h"

namespace vx {

// The app's settings, kept on the account so that another PC finds them again. A copy leaves at most a minute after a change,
// and only then. A newer copy made on another PC is offered, never put in place without a yes.
class Backup : private juce::Timer
{
public:
    struct Source { juce::PropertiesFile* file; std::function<bool(const juce::String&)> keep; };

    Backup(Account& a, const juce::String& appName, std::vector<Source> s) : account(a), app(appName), sources(std::move(s))
    {
        auto& p = props();
        if (p.getValue("backupPc").length() != 16) p.setValue("backupPc", juce::Uuid().toString().substring(0, 16));
        startTimer(3000);
    }

    std::function<void()> beforeSave;                                      // the app writes its settings in its file(s)
    std::function<void(juce::Time, std::function<void(bool)>)> onFound;    // another PC's copy: put it here? (yes / no)
    std::function<void()> onRestore;                                       // yes: close the page, putBack(), open it again

    // The copy to put in place, once nobody holds the settings files any more
    static void putBack()
    {
        for (auto& [file, values] : waiting())
        {
            juce::PropertiesFile::Options o;
            juce::PropertiesFile p(file, o);
            for (auto& k : values.getAllKeys()) p.setValue(k, values[k]);
            p.saveIfNeeded();
        }
        waiting().clear();
    }

    juce::var collect() const
    {
        auto* o = new juce::DynamicObject();
        for (size_t i = 0; i < sources.size(); ++i)
        {
            const auto& all = sources[i].file->getAllProperties();
            for (auto& k : all.getAllKeys())
                if (sources[i].keep(k)) o->setProperty(juce::String((int) i) + "." + k, all[k]);
        }
        return juce::var(o);
    }

    void restore(const juce::var& saved)
    {
        for (size_t i = 0; i < sources.size(); ++i)
        {
            juce::StringPairArray values;
            if (auto* o = saved.getDynamicObject())
                for (auto& p : o->getProperties())
                {
                    const auto name = p.name.toString(), key = name.fromFirstOccurrenceOf(".", false, false);
                    if (name.upToFirstOccurrenceOf(".", false, false) == juce::String((int) i) && sources[i].keep(key)) values.set(key, p.value.toString());
                }
            waiting().push_back({ sources[i].file->getFile(), values });
        }
        if (onRestore) onRestore();
    }

private:
    juce::PropertiesFile& props() const { return *sources.front().file; }
    static std::vector<std::pair<juce::File, juce::StringPairArray>>& waiting() { static std::vector<std::pair<juce::File, juce::StringPairArray>> w; return w; }
    juce::String path() const { return "/visxeur/api/reglages?app=" + app; }
    static juce::String text(const juce::var& v) { return juce::JSON::toString(v, true); }

    void timerCallback() override
    {
        if (!account.connected()) { ready = false; sent = {}; return startTimer(3000); }
        if (busy) return;
        startTimer(60000);
        if (beforeSave) beforeSave();
        if (!ready) return look();
        const auto mine = collect();
        if (text(mine) == sent) return;
        busy = true;
        auto* o = new juce::DynamicObject();
        o->setProperty("pc", props().getValue("backupPc"));
        o->setProperty("donnees", mine);
        account.call(path(), juce::var(o), [w = juce::WeakReference<Backup>(this), t = text(mine)](int st, juce::var r)
        {
            if (w == nullptr) return;
            w->busy = false;
            if (st != 200) return;
            w->sent = t;
            w->props().setValue("backupSeen", r["maj"].toString());
        });
    }

    // Once per sign-in: what the account already holds
    void look()
    {
        busy = true;
        account.call(path(), {}, [w = juce::WeakReference<Backup>(this)](int st, juce::var r)
        {
            if (w == nullptr) return;
            w->busy = false;
            if (st != 200) return;
            const auto when = (juce::int64) r["maj"];
            const auto theirs = r["donnees"];
            w->ready = true;
            if (when == 0) return w->startTimer(3000);
            if (text(theirs) == text(w->collect())) { w->sent = text(theirs); return; }
            if (r["pc"].toString() == w->props().getValue("backupPc") || when <= w->props().getValue("backupSeen").getLargeIntValue() || !w->onFound) return;
            w->busy = true;  // nothing leaves before the answer
            w->onFound(juce::Time(when), [w, when, theirs](bool yes)
            {
                if (w == nullptr) return;
                w->busy = false;
                w->props().setValue("backupSeen", juce::String(when));
                w->props().saveIfNeeded();
                if (yes) w->restore(theirs);
            });
        });
    }

    Account& account;
    const juce::String app;
    const std::vector<Source> sources;
    juce::String sent;
    bool ready = false, busy = false;
    JUCE_DECLARE_WEAK_REFERENCEABLE(Backup)
};

} // namespace vx
