#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

// Faster than the factory setting: how many MHz more, on an NVIDIA or an AMD card. The voltage is never touched.
// Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct CardTune
{
    bool found = false;               // a card that says something
    bool amd = false;                 // else NVIDIA
    int core = 0, memory = 0;         // MHz added now
    int coreMax = 0, memoryMax = 0;   // MHz that can be added; 0: locked by its maker
    int coreMin = 0, memoryMin = 0;   // never proposed: only to give back a card its owner had slowed down
    int coreNow = 0, memoryNow = 0;   // MHz it runs at, this second
    int heat = 0, load = 0;           // degrees, %
    char name[64] {};
};

constexpr int kCoreMost = 250, kMemoryMost = 1500;  // no card holds more without other changes

// NV_GPU_PERF_PSTATES20_INFO_V2, docs.nvidia.com/nvapi. The V1 is the same without its last part
struct Pstates20
{
    struct Delta { int32_t value, min, max; };                                                  // kHz
    struct Clock { uint32_t domain, type, editable; Delta delta; uint32_t data[5]; };            // domain: 0 the core, 4 the memory
    struct Voltage { uint32_t domain, editable, volt; Delta delta; };
    struct State { uint32_t id, editable; Clock clocks[8]; Voltage voltages[4]; };               // id 0: in game
    uint32_t version, editable, numStates, numClocks, numVoltages;
    State states[16];
    uint32_t numOver;
    Voltage over[4];
};
static_assert(sizeof(Pstates20) == 7416 && offsetof(Pstates20, numOver) == 7316, "the driver checks these sizes");

inline void readTune(const Pstates20& p, CardTune& t)
{
    for (uint32_t s = 0; s < std::min(p.numStates, 16u); ++s)
        if (p.states[s].id == 0)
            for (uint32_t c = 0; c < std::min(p.numClocks, 8u); ++c)
            {
                const auto& k = p.states[s].clocks[c];
                const int most = (k.editable & 1) != 0 ? std::max(0, k.delta.max / 1000) : 0;
                const int least = std::min(0, k.delta.min / 1000);
                if (k.domain == 0) { t.core = k.delta.value / 1000; t.coreMax = std::min(kCoreMost, most); t.coreMin = least; }
                if (k.domain == 4) { t.memory = k.delta.value / 1000; t.memoryMax = std::min(kMemoryMost, most); t.memoryMin = least; }
            }
}

// The MHz to add, as this card takes them. Never less than the factory setting (but to give back what there was), never more than the card says
inline int coreFor(const CardTune& card, int mhz, bool giveBack) { return std::clamp(mhz, giveBack ? card.coreMin : 0, card.coreMax); }
inline int memoryFor(const CardTune& card, int mhz, bool giveBack) { return std::clamp(mhz, giveBack ? card.memoryMin : 0, card.memoryMax); }

// What is asked of NVIDIA's driver: these two numbers in game, nothing else
inline Pstates20 wantedTune(const CardTune& card, int core, int memory, bool giveBack = false)
{
    Pstates20 p {};
    p.numStates = 1;
    auto add = [&](uint32_t domain, int mhz, int most)
    {
        if (most <= 0) return;
        auto& k = p.states[0].clocks[p.numClocks++];
        k.domain = domain;
        k.delta.value = mhz * 1000;
    };
    add(0, coreFor(card, core, giveBack), card.coreMax);
    add(4, memoryFor(card, memory, giveBack), card.memoryMax);
    return p;
}

// AMD's driver takes the clock itself (RX 5000 to 7000) or the MHz to add (RX 9000). Counted from the factory's number, both are the same
struct AmdClock { int now = 0, factory = 0, lo = 0, hi = 0, step = 1; };
inline void readAmd(const AmdClock& c, int most, int& added, int& addMax, int& addMin)
{
    added = c.now - c.factory;
    addMax = std::clamp(c.hi - c.factory, 0, most);
    addMin = std::min(0, c.lo - c.factory);
}
inline int amdValue(const AmdClock& c, int added) { return std::clamp(c.factory + added / std::max(1, c.step) * std::max(1, c.step), c.lo, c.hi); }

// Taken as asked? NVIDIA's driver rounds to its own steps (15 MHz for the core)
inline bool tuned(const CardTune& card, int core, int memory, bool giveBack = false)
{
    return (card.coreMax <= 0 || std::abs(card.core - coreFor(card, core, giveBack)) <= 15)
        && (card.memoryMax <= 0 || std::abs(card.memory - memoryFor(card, memory, giveBack)) <= (card.amd ? 10 : 30));
}
}
