#pragma once

#include "nlp_base/common/utilit.h"
#include <unordered_map>

class CAgramtab;
class CLemWord;

/*
	The fix list of the homonym weights (Dicts/Morph/<language>/HomonymFixList.txt, formerly StatData.txt compiled to
	homoweight.bin), read by the postmorphology. A line is
		FORM LEMMA POS [GRAMMEMS] WEIGHT|KEEP
	"*" as FORM continues the group of the previous form. A homonym of a word with this form (upper case) gets the weight
	m_lFreqHom if it has the lemma and one of its gramcodes has the part of speech (the forms of a verb are one part of
	speech, so are the adjectives) and all the grammems; the homonyms not listed keep the weight 1. KEEP instead of
	a weight: the neural tagger must not delete the homonym (m_bNeuralKeep), the rules and the syntax decide
	("ноту до": the model removes the rare note ДО even where it is the note).
	The weights are compared by the syntax (the ratio 1000 deletes a homonym, 50 prefers a clause variant); in the Russian
	postmorphology a weight > 50 switches off the weights of the neural tagger for the word.
*/
class CHomonymFixList
{
    struct CItem
    {
        std::string m_Lemma;
        part_of_speech_t m_Pos;
        grammems_mask_t m_Grammems;
        long m_Weight;
        bool m_bKeep;
    };
    std::unordered_map<std::string, std::vector<CItem>> m_Items;
    const CAgramtab* m_pGramTab = nullptr;

    bool Match(const CItem& item, const class CHomonym& h) const;

public:
    void Load(const std::string& path, const CAgramtab* gramtab);
    void Apply(CLemWord& w) const;
    size_t size() const { return m_Items.size(); }
};
