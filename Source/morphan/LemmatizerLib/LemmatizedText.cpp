#include "nlp_base/lemmatizer_base_lib/Lemmatizers.h"
#include "LemmatizedText.h"
#include "nlp_base/lemmatizer_base_lib/MorphanHolder.h"

#include <fstream>

// the combining acute and grave accents (U+0301, U+0300)
static std::string RemoveStressMarks(const std::string& s)
{
    if (s.find("\xCC") == std::string::npos)
    {
        return s;
    }
    std::string r = s;
    for (const char* mark : {"\xCC\x81", "\xCC\x80"})
    {
        for (size_t i = r.find(mark); i != std::string::npos; i = r.find(mark, i))
        {
            r.erase(i, 2);
        }
    }
    return r;
}

CLemmatizedText::CLemmatizedText(MorphLanguageEnum l)
{
    m_Language = l;
};

void CLemmatizedText::CreateFromTokenized(const CGraphmatFile* Gr)
{
    auto lemmatizer = GetMHolder(m_Language).m_pLemmatizer;

    m_LemWords.clear();

    bool bInFixedExpression = false;
    bool bHasSpaceAfter = true;
    short oborot_no = -1;
    for (const CGraLine& token : Gr->GetUnits())
    {
        //=====   do not lemmatize oborots with EXPR=Fixed!
        if (token.HasDes(OFixedOborot))
        {
            bInFixedExpression = true;
        };
        if (token.HasDes(OEXPR1))
        {
            oborot_no = token.GetOborotNo();
        }

        CLemWord word(m_Language);
        word.CreateFromToken(token);
        word.m_pOborDic = Gr->GetOborDic();
        word.m_bHasSpaceBefore = bHasSpaceAfter;
        bHasSpaceAfter = word.m_bSpace || token.HasSingleSpaceAfter();

        if (bInFixedExpression)
        {
            if (token.HasDes(OEXPR2))
                bInFixedExpression = false;
        }
        else if (m_Language == token.GetTokenLanguage())
        {
            // a word with a character that does not exist in the dictionary encoding (e.g. Ukrainian "ґ") is not
            // lemmatized; the stress marks are removed ("Москва́")
            std::vector<CFormInfo> paradigms;
            lemmatizer->CreateParadigmCollection(false, RemoveStressMarks(token.GetToken()), !token.HasDes(OLw), true,
                                                 paradigms);
            for (auto& p : paradigms)
            {
                CHomonym* h = word.AddNewHomonym();
                h->SetHomonym(&p);
                word.InitLevelSpecific(oborot_no, h);
            }
        }
        word.CreateDefaultHomonym(oborot_no);
        m_LemWords.push_back(word);

        if (token.HasDes(OEXPR2))
        {
            oborot_no = -1;
        }
    }
}

MorphLanguageEnum CLemmatizedText::GetDictLanguage() const
{
    return m_Language;
}

bool CLemmatizedText::SaveToFile(std::string filename) const
{
    try
    {
        std::ofstream outp(filename.c_str(), std::ios::binary);
        if (!outp.is_open())
            return false;
        for (auto& w : m_LemWords)
        {
            assert(w.m_bSpace || w.GetHomonymsCount() > 0);
            for (size_t i = 0; i < w.GetHomonymsCount(); ++i)
            {
                outp << w.GetDebugString(w.GetHomonym(i), i == 0) << "\n";
            }
        }
    }
    catch (...)
    {
        return false;
    }
    return true;
}
