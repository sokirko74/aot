// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Lemmatizer (www.aot.ru)
// ==========  Copyright by Alexey Sokirko, Andrey Putrin

#pragma once
#pragma warning(disable : 4786)

#include "nlp_base/graphan/GraphanLib/GraphmatFile.h"
#include "nlp_base/lemmatizer_base_lib/Lemmatizers.h"
#include "LemWord.h"

class CLemmatizedText
{
    MorphLanguageEnum m_Language;

public:
    std::vector<CLemWord> m_LemWords;

    CLemmatizedText(MorphLanguageEnum l);

    MorphLanguageEnum GetDictLanguage() const;
    bool SaveToFile(std::string filename) const;
    void CreateFromTokenized(const CGraphmatFile* piGraphmatFile);
};

inline bool CheckIfHomonymPlmLine(const std::string& strPlmLine)
{
    return strPlmLine[0] == ' ';
}
