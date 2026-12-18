#pragma once

#include "nlp_base/common/utilit.h"
#include "morphan/LemmatizerLib/LemTextCreator.h"
#include "SentencesCollection.h"
#include "synan/MAPostLib/PostMorphInterface.h"

class CSyntaxHolder : public CLemTextCreator
{
public:
    CSentencesCollection m_Synan;
    CPostMorphInteface* m_pPostMorph;

    CSyntaxHolder(MorphLanguageEnum l);
    ~CSyntaxHolder();

    void LoadSyntax();
    void ClearHolder();
    bool GetSentencesFromSynAn(std::string str, bool bFile);

    std::string GetClauseTypeDescr(const CClause& C, int ClauseTypeNo) const;
};

// false: LoadSyntax does not load the neural tagger of RML_NEURAL_TAGGER_RU (rml.ini or the environment); the tests whose
// references are made without the model (TestMapost, the unit tests of the semantics)
void SetNeuralTaggerFromSettings(bool value);
