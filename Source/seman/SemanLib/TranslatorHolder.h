#pragma once

#include "assert.h"
#include "nlp_base/common/util_classes.h"
#include "nlp_base/dicts/StructDictLib/Ross.h"
#include "nlp_base/dicts/StructDictLib/StructDictConsts.h"
#include "dicts/BinaryDictsLib/AspPairDict.h"
#include "dicts/BinaryDictsLib/FreqDict.h"
#include "dicts/BinaryDictsLib/DerivDict.h"
#include "dicts/BinaryDictsLib/BinaryDictionary.h"

#include "synan/SynanLib/SyntaxHolder.h"

#include <memory>

class CStructDictHolder;
class CRusGramTab;
class CEngGramTab;

class CTranslatorHolder
{
    // the Russian syntax: its own one, or the one of the program (aot_ru_daemon shares it with the syntax requests,
    // one MAPost with the neural tagger in memory)
    std::unique_ptr<CSyntaxHolder> m_OwnRusHolder;
    CSyntaxHolder* m_pRusHolder;

public:
    CTranslatorHolder();
    virtual ~CTranslatorHolder();

    CBinaryDictionary m_BinaryDict;
    CFreqDict m_HudFreq;
    CFreqDict m_CompFreq;
    CFreqDict m_FinFreq;
    CFreqDict m_AdjNounDualFreq;
    CAspPairDict m_AspDict;
    long m_LastUpdateTime;
    bool m_bSilentMode;
    std::string m_LastError;

    const CLemmatizer* GetRusLemmatizer() const;
    const CLemmatizer* GetEngLemmatizer() const;
    const CLemmatizer* GetLemmatizer(MorphLanguageEnum langua) const;
    const CRusGramTab* GetRusGramTab() const;
    const CEngGramTab* GetEngGramTab() const;
    const CAgramtab* GetGramTab(MorphLanguageEnum langua) const;
    CSentencesCollection* GetSynan();
    const CThesaurus* GetThes(int ThesId) const;
    std::string GetThesStr(int ThesId) const;

    void InitThesaurus(int ThesId);
    // before Init(): use the Russian syntax of the caller (loaded by the caller or by Init) instead of its own one
    void SetRussianSyntaxHolder(CSyntaxHolder* pHolder);
    void Init();

    StringVector GetAspVerb(uint32_t ParadigmId, bool IsPerfective);
    StringVector GetAspVerb(std::string Verb, bool IsPerfective);
    void ErrorMessage(std::string Mess);
    bool MakeSyntaxStr(const char* text, CMyTimeSpanHolder& GlobalSpan);
    uint32_t GetFirstParadigmIdAndLemma(const MorphLanguageEnum langua, std::string WordForm,
                                        part_of_speech_mask_t Poses, std::string& ResultLemma) const;
    uint32_t GetFirstParadigmId(const MorphLanguageEnum langua, std::string WordForm,
                                part_of_speech_mask_t Poses) const;
    std::string GetThesPath(int ThesId) const;
};
