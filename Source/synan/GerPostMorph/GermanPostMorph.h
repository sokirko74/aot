
#ifndef __GermanPostMorph_h
#define __GermanPostMorph_h

#include "../MAPostLib/PostMorphInterface.h"
#include "../SimpleGrammarLib/SimpleGrammar.h"
#include "morphan/LemmatizerLib/HomonymFixList.h"

class CGermanPostMorph : public CPostMorphInteface
{
    CWorkGrammar m_PersonGrammar;
    const CAgramtab* m_GerGramTab;
    CHomonymFixList m_HomonymFixList;

public:
    CGermanPostMorph();
    ~CGermanPostMorph();

    void ProcessData(CLemmatizedText& text) override;
    bool Init(const CAgramtab* GerGramTab);
};

#endif
