#pragma once

#include <vector>
#include <string>
#include "nlp_base/common/utilit.h"
#include "morphan/LemmatizerLib/LemmatizedText.h"

using namespace std;

class CPostMorphInteface
{
public:
    MorphLanguageEnum m_Language;
    bool m_bCanChangeInputText;
    bool m_bHumanFriendlyOutput;

    virtual void ProcessData(CLemmatizedText& text) = 0;

    // the neural disambiguation after the rules (see CNeuralTagger): a word keeps only the reading the model chooses
    // with the probability >= threshold among the readings the rules left
    virtual void LoadNeuralTagger(const std::string& dir, double threshold, int threads)
    {
        throw std::runtime_error("no neural tagger for this language");
    };

    CPostMorphInteface() : m_Language(morphUnknown) {};

    virtual ~CPostMorphInteface() {};
};
