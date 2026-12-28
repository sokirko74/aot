#pragma once
#include <string>
#include <unordered_map>

// the lexical association of a head and a dependent (with its preposition) by the pairs harvested from Flibusta
// (Dicts/SemanPMI, see its README.md)
class CLexAssoc
{
    std::unordered_map<std::string, uint32_t> m_Heads, m_Deps, m_Pairs;

    double m_N = 0;

public:
    bool Load(const std::string& path);
    bool IsEmpty() const { return m_N == 0; }
    // false if a word is rare (no marginal count)
    bool GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi,
                uint32_t& count) const;
    static const CLexAssoc* GetInstance();
};
