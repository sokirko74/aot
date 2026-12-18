// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Posmorphological Module (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Alexey Sokirko (1999-2002)

#pragma once

#include "nlp_base/common/util_classes.h"
#include "PostMorphInterface.h"
#include "morphan/LemmatizerLib/LemWord.h"

#include "morphan/LemmatizerLib/LemmatizedText.h"
#include "morphan/LemmatizerLib/HomonymFixList.h"
#include "nlp_base/lemmatizer_base_lib/Lemmatizers.h"
#include "nlp_base/agramtab/RusGramTab.h"
#include "list"
#include <memory>
#include "NeuralTagger.h"

struct CFixedColloc
{
    std::string m_LemmaStr;
    struct CLemmaAndPOS
    {
        std::string m_Lemma;
        BYTE m_POS;
    };
    std::vector<CLemmaAndPOS> m_Lemmas;
    long m_MainWordNo;
    std::string m_InterfaceString;
    CFixedColloc(std::string LemmaStr, long MainWordNo, std::string InterfaceString, const CAgramtab* m_piRusGramTab);
    CFixedColloc() { m_MainWordNo = -1; };
};

struct CSurnameSuffix
{
    std::string m_Suffix;
    std::string m_GramCode;
    uint32_t m_ParadigmNo;
};

struct CLemmaAndCodes
{
    std::string m_Lemma;
    std::string m_GramCodes;
};

typedef std::list<CLemWord> LineCollection;

typedef LineCollection::iterator CLineIter;
typedef LineCollection::const_iterator CConstLineIter;

typedef CSmallVector<CLemmaAndCodes, 20> SurnameHypotsVec;
struct CFIOFormat;

class CMAPost : public CPostMorphInteface
{
    //грамматический код ДУРНОВО (неизменяеммое существительное всех родов)
    std::string m_DURNOVOGramCode;
    std::set<std::string> m_AbbrIndeclGramCodes;
    // the lemmas of adjectives that became surnames in a group ФИО of this text (Торопецкая)
    std::set<std::string> m_AdjectiveSurnames;
    std::list<CLemWord> m_Words;
    std::unique_ptr<CNeuralTagger> m_pNeuralTagger;
    double m_NeuralThreshold = 0.95;
    void NeuralTagSentence(const std::vector<CLineIter>& sent);
    static const long MaxNeuralHomonymWeight = 50;
    // the model is not sure: a homonym this times less probable than the best one is deleted
    static constexpr double NeuralDeleteRatio = 1000;
    void SetNeuralHomonymWeights(CLemWord& w, const std::vector<std::vector<std::vector<size_t>>>& match,
                                 const std::vector<float>& scores, const std::vector<bool>& allowed, double max_s);

    bool is_russian_numeral(std::string& word) const;

public:
    CMAPost();
    ~CMAPost();

public:
    void Init(const CLemmatizer* RusLemmatizer, const CAgramtab* RusGramTab);
    void ProcessData(CLemmatizedText& text) override;
    void LoadNeuralTagger(const std::string& dir, double threshold, int threads) override;
    CLineIter Remove(CLineIter it, bool bRemoveSpaceAfterDeletedWord);
    CLineIter PassSpaces(CLineIter it);
    CLineIter BackSpaces(CLineIter it);
    CLineIter NextNotSpace(CLineIter it);

protected:
    const CLemmatizer* m_pRusLemmatizer;
    const CRusGramTab* m_pRusGramTab;
    std::vector<CFixedColloc> m_FixedCollocs;
    CHomonymFixList m_HomonymFixList;
    void RunRules();
    int Count() const { return m_Words.size(); };

    std::string GetSimilarNumAncode(const std::string& Lemma, const std::string& Flexia, bool IsNoun);
    bool HasParadigmOfFormAndPoses(std::string WordForm, part_of_speech_mask_t Poses) const;
    bool NounHasObviousPluralContext(CLineIter it);

protected:
    //rules
    void Odnobuk();
    void Cifrdef();
    void ILeDefLe();
    void Memlem();
    void ParticipleAndVerbInOneForm();
    void PronounP_Pronoun_Homonymy();
    void FixedCollocations();
    void ReadCollocs();
    void CorrectOborots();
    void SemiAdjectives();
    void SemiNouns();
    void Rule_UZHE();
    void Rule_SAM();
    void Rule_DO();
    void Rule_KAK();
    void Rule_Ideclinable();
    void Rule_DeadPlurals();
    void Rule_RelationalAdjective();
    void Rule_ExpandIndeclinableGramcodes();
    void OtherRules();
    void Rule_NeuralTagger();

    std::string GetNormSurnameSuffix(uint32_t ParadigmNo) const;
    void Rule_QuoteMarks();
    void Rule_ILE();
    void Rule_KAK_MOZHNO();
    void Rule_Redublication();
    void Rule_CHTO_ZA();
    void Rule_VOT_UZHE();
    void Rule_Fio();
    void Rule_AdjectiveSurnames();

    bool CanBeDubleDelimiter(CLineIter it);
    void InsertComma(CLineIter it);
    void Rule_UnknownNames();
    void Rule_PredictProperNames();
    bool IsSentenceStart(CLineIter it) const;
    void Rule_SOROK();
    void Rule_Abbreviation();
    // по-восточному
    void Rule_AdverbFromAdjectives();
    uint32_t GetAdjectiveParadigmId(std::string WordForm, bool bLemma) const;
    CLineIter AddCollocation(CLineIter start_it, CLineIter end_it, CLineIter main_it, bool HasEndtSent, int CollocNo);
    void Rule_FilterProperName();
    void Rule_HomonymFixList();
    void Rule_DeleteRareHomonyms();
    void Rule_ChangePatronymicLemmas();
    void Rule_Interjections();
    bool FilterPostMorphWords();
    bool FilterOnePostLemWord(CLemWord& W, uint16_t tagid, uint16_t tagid2) const;
    void Rule_TwoPredicates();
    void SolveAmbiguityUsingRuleForTwoPredicates(CLineIter start, CLineIter end);
    bool SetFioFormat(const CFIOFormat* Format, CLineIter it);
};
