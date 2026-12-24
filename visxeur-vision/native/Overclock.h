#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

// Faster than the factory setting, as NVIDIA's driver takes it: how many MHz more. The voltage is never touched.
// Without JUCE (tested in tests/filter_test.cpp)
namespace vv
{
struct CardTune
{
    bool found = false;               // an NVIDIA card that says something
    int core = 0, memory = 0;         // MHz added now
    int coreMax = 0, memoryMax = 0;   // MHz that can be added; 0: locked by its maker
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
                if (k.domain == 0) { t.core = k.delta.value / 1000; t.coreMax = std::min(kCoreMost, most); }
                if (k.domain == 4) { t.memory = k.delta.value / 1000; t.memoryMax = std::min(kMemoryMost, most); }
            }
}

// What is asked of the driver: these two numbers in game, nothing else. Never less than the factory setting, never more than the card says
inline Pstates20 wantedTune(const CardTune& card, int core, int memory)
{
    Pstates20 p {};
    p.numStates = 1;
    auto add = [&](uint32_t domain, int mhz, int most)
    {
        if (most <= 0) return;
        auto& k = p.states[0].clocks[p.numClocks++];
        k.domain = domain;
        k.delta.value = std::clamp(mhz, 0, most) * 1000;
    };
    add(0, core, card.coreMax);
    add(4, memory, card.memoryMax);
    return p;
}

// Taken as asked? The driver rounds to its own steps (15 MHz for the core)
inline bool tuned(const CardTune& card, int core, int memory)
{
    return (card.coreMax <= 0 || std::abs(card.core - std::clamp(core, 0, card.coreMax)) <= 15)
        && (card.memoryMax <= 0 || std::abs(card.memory - std::clamp(memory, 0, card.memoryMax)) <= 30);
}
}
