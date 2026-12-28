// Catalogue sanity and apply/undo round trips on the in-memory backend: g++ -std=c++17 -DVM_FAKE tests/mods_test.cpp Mods.cpp
#include "../Mods.h"
#include <cassert>
#include <cstdio>
#include <set>
#include <string>

int main()
{
    std::set<std::string> ids;
    int perCat[5] = {};
    for (auto& m : vm::catalog())
    {
        assert(ids.insert(m.id).second);                         // unique ids
        assert(m.category >= 0 && m.category < 5);
        assert((m.special != vm::Special::none) != !m.regs.empty());  // either registry values or a special, not both
        ++perCat[m.category];
    }
    for (int c : perCat) assert(c >= 3);

    vm::Store store;
    const auto& ext = *vm::find("extensions");                   // HideFileExt: set by the user to 1 before
    vm::writeDword(ext.regs[0].key, ext.regs[0].value, 1);
    assert(!vm::isOn(ext, store));
    assert(vm::apply(ext, true, store) && vm::isOn(ext, store));
    vm::apply(ext, true, store);                                 // applying twice keeps the first original
    assert(vm::apply(ext, false, store) && !vm::isOn(ext, store));
    uint32_t v = 9;
    assert(vm::readDword(ext.regs[0].key, ext.regs[0].value, v) && v == 1);  // the user's own value is back
    assert(store.empty());

    const auto& rec = *vm::find("norecent");                      // values that did not exist are removed again
    vm::apply(rec, true, store);
    assert(vm::isOn(rec, store));
    vm::apply(rec, false, store);
    assert(!vm::readDword(rec.regs[0].key, rec.regs[0].value, v) && !vm::readDword(rec.regs[1].key, rec.regs[1].value, v));

    const auto& gm = *vm::find("gamemode");                       // off for a mod VX Mods never applied: untouched
    vm::writeDword(gm.regs[0].key, gm.regs[0].value, 1);
    vm::apply(gm, false, store);
    assert(vm::readDword(gm.regs[0].key, gm.regs[0].value, v) && v == 1);

    const auto& pw = *vm::find("power");
    assert(vm::apply(pw, true, store) && vm::isOn(pw, store));
    assert(vm::apply(pw, false, store) && !vm::isOn(pw, store) && store.empty());
    const auto& clr = *vm::find("clear");                        // transparent and dock go together
    const auto& flo = *vm::find("floating");
    vm::apply(clr, true, store);
    vm::apply(flo, true, store);
    assert(vm::isOn(flo, store) && vm::isOn(clr, store));
    vm::apply(flo, false, store);
    vm::apply(clr, false, store);
    assert(!vm::isOn(flo, store) && !vm::isOn(clr, store));
    std::puts("mods ok");
}
