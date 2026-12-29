#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// the lexical association of a head and a dependent (with its preposition) by the pairs harvested from Flibusta
// (Dicts/SemanPMI, see its README.md)
class CLexAssoc
{
    // the counts of the lines H, D and P by the 64-bit hash of the line kind and its fields (no strings: 2.4 s and
    // 390 MB for 3M keys in unordered_map<string>), sorted by the hash
    std::vector<std::pair<uint64_t, uint32_t>> m_Counts;
    bool Find(uint64_t key, uint32_t& count) const;

    double m_N = 0;

public:
    bool Load(const std::string& path);
    bool IsEmpty() const { return m_N == 0; }
    // false if a word is rare (no marginal count)
    bool GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi,
                uint32_t& count) const;
    static const CLexAssoc* GetInstance();
};
