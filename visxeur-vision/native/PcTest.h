#pragma once

// "--pc-test": the build machine switches each Windows setting and each game's file on then off, and pc-test.txt says whether everything came back
juce::String pcSelfTest()
{
    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("vxoptic-pc-test");  // not the player's own settings
    juce::String out;
    auto say = [&](const juce::String& what, const juce::String& result) { out << what << ": " << result << "\n"; };
    {
        juce::PropertiesFile props(dir.getChildFile("test.settings"), juce::PropertiesFile::Options());
        ui::PerformancePage page(props);
        for (size_t i = 0; i < page.win.size(); ++i)
        {
            const bool was = page.isOn(i);
            const auto key = ui::PerformancePage::kept(i);
            if (was) page.turn(i, false);
            const bool on = page.turn(i, true) && page.isOn(i);
            const auto before = props.getValue(key);
            const bool off = page.turn(i, false) && !page.isOn(i) && !props.containsKey(key);
            page.turn(i, true);
            const bool same = props.getValue(key) == before;  // what it replaces now is what it replaced then: it did come back
            if (!was) page.turn(i, false);
            props.removeValue(key);
            say(page.win[i]->getButtonText(), !on ? "FAILED to switch on" : !off ? "FAILED to switch off" : !same ? "FAILED to come back: " + before + " / " + props.getValue(key) : "ok, was " + before);
        }

        // The button leaves alone what the player had already switched on
        page.turn(0, true);
        props.removeValue(ui::PerformancePage::kept(0));
        std::vector<bool> first, after;
        for (size_t i = 0; i < page.win.size(); ++i) first.push_back(page.isOn(i));
        page.optimize();
        const bool all = page.nothingLeft();
        page.optimize();
        for (size_t i = 0; i < page.win.size(); ++i) after.push_back(page.isOn(i));
        say("everything, then back", all && first == after ? "ok" : "FAILED");

        for (auto& game : vv::gameTunes())
        {
            const auto c = std::make_unique<ui::TunePanel>(game, props);
            c->refresh();
            auto files = [&]
            {
                std::pair<juce::MemoryBlock, juce::MemoryBlock> b;
                ui::gameFile(c->game.name, c->game.format).loadFileAsData(b.first);
                ui::gameFile(c->game.name, c->game.choiceFormat).loadFileAsData(b.second);
                return b;
            };
            const auto original = files();
            if (original.first.isEmpty()) { say(c->game.name, "no file"); continue; }
            c->potato.setToggleState(true, juce::sendNotificationSync);
            const auto light = files();
            const bool lighter = light.first != original.first && c->potato.getToggleState();
            bool chosen = true;
            if (c->choice != nullptr)
            {
                c->choose(2);
                const auto wide = files();
                chosen = wide != light && c->choice->pills[2]->getToggleState();
                c->choose(3);
                c->choose(0);
                chosen = chosen && files() == light;
            }
            c->potato.setToggleState(false, juce::sendNotificationSync);
            say(c->game.name, !lighter ? "FAILED, no potato (" + c->note.getText() + ")" : !chosen ? "FAILED, no choice (" + c->note.getText() + ")" : files() != original ? "FAILED to come back" : "ok");
        }
        // The sensitivity: read in each game that says it, written where it stays
        for (auto& game : vv::sensGames())
        {
            if (*game.key == 0) continue;
            ui::SensPanel c(game, props);
            const double was = c.valueIn(game);
            if (was <= 0) { say(juce::String("sens ") + game.name, "no file"); continue; }
            if (!game.writes) { say(juce::String("sens ") + game.name, "ok, " + juce::String(was)); continue; }
            juce::MemoryBlock before, after;
            const auto file = ui::gameFile(game.name, game.format);
            file.loadFileAsData(before);
            c.write({ { game.key, "0.25", true } });
            const bool set = c.valueIn(game) == 0.25;
            c.write({});
            file.loadFileAsData(after);
            say(juce::String("sens ") + game.name, !set ? "FAILED, not written" : before != after ? "FAILED to come back" : "ok, " + juce::String(was));
        }
    }
    dir.deleteRecursively();
   #if JUCE_WINDOWS
    {
        // A game as Windows' Game Mode writes it down: a program with an icon, in a folder a store would use
        const auto store = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("steamapps/common/Jeu de test"), exe = store.getChildFile("jeu.exe");
        const juce::String key("HKEY_CURRENT_USER\\System\\GameConfigStore\\Children\\vxoptic-test");
        store.createDirectory();
        juce::File::getSpecialLocation(juce::File::currentExecutableFile).copyFileTo(exe);  // not one of Windows' own: their icons are in another file
        juce::WindowsRegistry::setValue(key + "\\MatchedExeFullPath", exe.getFullPathName());
        const auto found = ui::gamesHere({}, {}, {}), without = ui::gamesHere({}, {}, { "jeu.exe" });
        const auto it = std::find_if(found.begin(), found.end(), [](auto& g) { return g.program == "jeu.exe"; });
        const bool gone = std::none_of(without.begin(), without.end(), [](auto& g) { return g.program == "jeu.exe"; });
        int solid = 0;
        if (it != found.end()) for (int y = 0; y < it->icon.getHeight(); ++y) for (int x = 0; x < it->icon.getWidth(); ++x) solid += it->icon.getPixelAt(x, y).getAlpha() > 127;
        say("games of this PC", it == found.end() ? "FAILED, not found" : it->name != "Jeu de test" || solid < 200 || !gone ? "FAILED: " + it->name + ", icon " + juce::String(it->icon.getWidth()) + " px, " + juce::String(solid) + " solid"
                                : "ok, " + juce::String((int) found.size()) + " found, icon " + juce::String(it->icon.getWidth()) + " px, " + juce::String(solid) + " solid, colour " + it->tint.toString());
        juce::WindowsRegistry::deleteKey(key);
        store.deleteRecursively();
    }
   #endif
    {
        std::array<std::vector<float>, 3> got;  // the box (some networks never answer for it), then two cities
        vv::ping({ "", "dynamodb.us-east-1.amazonaws.com", "dynamodb.eu-west-3.amazonaws.com" }, 443, [&got](size_t which, float ms) { got[which].push_back(ms); }, false);
        juce::String line;
        for (auto& g : got) { const auto p = vv::pingOf(g); line << p.ms << " ms (" << (int) g.size() << " asked, moves " << p.shake << ", lost " << p.lost << " %)  "; }
        say("network, way " + juce::String((int) vv::wayOut()), (vv::pingOf(got[1]).ms < 1 || vv::pingOf(got[2]).ms < 1 ? "FAILED " : "ok ") + line);
    }
    {
        const auto p = vv::readPc();
        juce::String line = juce::String(p.card.c_str()) + ", " + juce::String(p.ramGb) + " GB (" + juce::String(p.ramUsed) + " % used), sticks";
        for (auto& s : p.sticks) line << " " << s.mb << "/" << s.rated << "/" << s.runs << (s.soldered ? " soldered" : s.desktop ? " desktop" : "");
        line << ", disk " << juce::String(p.freeGb, 0) << " of " << juce::String(p.diskGb, 0) << " GB, hard drive " << p.hdd << ", driver " << p.driverDays << " days, up " << p.upDays << " days, laptop " << (int) p.laptop
             << ", two cards " << (int) p.otherCard << ", wrong port " << (int) p.wrongPort << ", score " << vv::scoreOf(vv::checkup(p));
        say("this PC", (p.ramGb < 1 || p.freeGb < 1.0 || p.card.empty() || p.wrongPort ? "FAILED " : "ok ") + line);
    }
    vv::calmBackground(true);  // the workflow looks at a browser's priority meanwhile
    juce::Thread::sleep(3000);
    vv::calmBackground(false);
    return out;
}
