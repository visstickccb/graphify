#pragma once
#include <algorithm>
#include <numeric>
#include <string>
#include <vector>

// Whether a name is the one being typed, in the search of both apps. Small letters without accents. Without JUCE (tested in VX Optic's tests/filter_test.cpp)
namespace ui
{
// Letters wrong, missing, too many or swapped between what is typed and the start of a word
inline int slips(const std::string& typed, const std::string& word)
{
    std::vector<std::vector<int>> d(typed.size() + 1, std::vector<int>(word.size() + 1));
    std::iota(d[0].begin(), d[0].end(), 0);
    for (size_t i = 1; i <= typed.size(); ++i)
    {
        d[i][0] = (int) i;
        for (size_t j = 1; j <= word.size(); ++j)
        {
            d[i][j] = std::min({ d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (typed[i - 1] != word[j - 1] ? 1 : 0) });
            if (i > 1 && j > 1 && typed[i - 1] == word[j - 2] && typed[i - 2] == word[j - 1]) d[i][j] = std::min(d[i][j], d[i - 2][j - 2] + 1);
        }
    }
    return *std::min_element(d.back().begin(), d.back().end());
}

// The lower, the better. -1: not that one. Every word typed has to be somewhere
inline int match(const std::vector<std::string>& typed, const std::vector<std::string>& name, const std::vector<std::string>& others)
{
    int total = 0;
    for (auto& t : typed)
    {
        const int allowed = t.size() >= 8 ? 2 : t.size() >= 4 ? 1 : 0;
        int best = -1;
        auto see = [&](const std::vector<std::string>& in, int start, int inside, int wrong)
        {
            for (size_t i = 0; i < in.size(); ++i)
            {
                const auto at = in[i].find(t);
                const int s = at == 0 ? start + (i > 0 ? 1 : 0) : at != std::string::npos && t.size() > 2 ? inside : allowed > 0 && slips(t, in[i]) <= allowed ? wrong : -1;
                if (s >= 0 && (best < 0 || s < best)) best = s;
            }
        };
        see(name, 0, 3, 5);
        see(others, 4, 6, 8);
        if (best < 0) return -1;
        total += best;
    }
    return total;
}
}
