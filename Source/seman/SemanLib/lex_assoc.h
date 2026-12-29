#pragma once
#include "lex_assoc_format.h"
#include <memory>
#include <string>

// the lexical association of a head and a dependent (with its preposition) by the pairs harvested from Flibusta
// (Dicts/SemanPMI, see its README.md): the automaton pmi_pairs.automat (lex_assoc_format.h) built by PmiAutomGen
class CLexAssoc
{
    std::unique_ptr<CMorphAutomat> m_Automat;
    double m_N = 0;
    // the value of a key (without the annotation char), false if the key is not in the automaton
    bool Find(const std::string& key, uint32_t& value) const;

public:
    bool Load(const std::string& path);
    bool IsEmpty() const { return m_N == 0; }
    // false if a word is rare (no marginal count) or not in the alphabet; a positive PMI needs 5 pairs
    bool GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi) const;
    static const CLexAssoc* GetInstance();
};
