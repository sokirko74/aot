// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Thesaurus Browser (www.aot.ru)
// ==========  Copyright by Alexey Sokirko (2000-2002)
#pragma once

#include "nlp_base/common/utilit.h"
#include "nlp_base/agramtab/agramtab.h"
#include "nlp_base/dicts/StructDictLib/Ross.h"
#include "Models.h"
#include <map>

const char FieldDelimiter[] = "#";

struct COborot
{
    uint16_t m_UnitNo;
    // m_OborotId is a unique ID  which was attached to each oborot in this  thesaurus
    // we cannot store in thesaurus OborotNo (m_UnitNo) since OborotNo changes every time when user inserts a new record to the beginning
    long m_OborotId;
    COborot() {};
    COborot(int OborotId) { m_OborotId = OborotId; };
    bool operator<(const COborot& X) const { return m_OborotId < X.m_OborotId; };
};

const int siLemma = 1;
const int siOb1 = 2;
const int siOb2 = 4;
const int siUpLw = 8;
const int siUpUp = 16;
const int siPlural = 32;

struct CInnerSynItem
{
    uint16_t m_TerminNo;
    std::string m_ItemStr;
    int m_Flags : 8;
    uint16_t m_OborotId;
    uint16_t m_OborotNo;
    BYTE m_ItemPos;
    CInnerSynItem() { m_Flags = 0; };

    bool operator<(const CInnerSynItem& X) const { return m_ItemStr < X.m_ItemStr; };
};

typedef int thesaurus_concept_t;
const thesaurus_concept_t UnknownConceptId = -1;
typedef std::unordered_set<thesaurus_concept_t> thesaurus_concept_set_t;

typedef int thesaurus_termin_t;
const thesaurus_termin_t UnknownTerminNo = -1;
typedef std::unordered_set<thesaurus_termin_t> thesaurus_termin_set_t;

struct CInnerTermin
{
    std::string m_TerminStr;
    std::string m_AbbrForm;
    int m_TerminId;
    short m_ModelNo;
    // the thesaurus the termin came from (LocThes, FinThes, CompThes, OmniThes): the thesauri were merged into one
    EThesType m_Domain;
    std::vector<long> m_TermItems;
};

struct CSynonym
{
    thesaurus_concept_t m_ConceptId;
    uint32_t m_TextEntryId;
    uint32_t m_DomainMask;
    CSynonym() {};
};

enum RelationEnum
{
    HIGHER = 10,
    WHOLE = 20,
    LOWER = 30,
    PART = 40
};

struct CRelat
{
    thesaurus_concept_t m_Concept1Id;
    thesaurus_concept_t m_Concept2Id;
    int m_RelationType;
};

typedef std::map<std::string, int> String2Int;

// "LOC", "FIN", "COMP", "OMNI" (the column Domain of TextEntr.txt)
extern EThesType GetThesTypeByDomainStr(const std::string& s);

class CThesaurus
{
    std::unordered_map<thesaurus_concept_t, std::string> m_ConceptId2Name;
    // the merged thesauri have concepts with equal names (IDENT, ORG, КОРПУС), the subgraphs of the former thesauri
    // are disjoint
    std::unordered_map<std::string, std::vector<thesaurus_concept_t>> m_ConceptName2Id;
    void dfs(thesaurus_concept_t conceptId, RelationEnum relationType, thesaurus_concept_set_t& concepts) const;
    void LoadModels(std::string FileName);
    bool LoadAtomicGroups(std::string Buff, CInnerModel& M);
    bool LoadModelRelations(std::string Buff, CInnerModel& M);
    bool LoadGroups(std::string Buff, CInnerModel& M);
    bool LoadOborots(std::string FileName);
    int GetModelNoByModelId(long ModelId) const;
    bool LoadTermins(std::string FileName);
    void GetConceptsByTextEntryId(uint32_t TextEntryId, std::vector<thesaurus_concept_t>& Concepts) const;
    void GetTextEntriesByConcept(thesaurus_concept_t ConceptId, std::vector<uint32_t>& TextEntries) const;
    bool LoadSynonyms(std::string FileName);
    const std::vector<thesaurus_concept_t>& GetConceptIdsByConceptStr(const std::string& ConceptStr) const;
    bool LoadConcepts(std::string FileName);
    bool LoadRelats(std::string FileName);

    bool LoadSynItems(std::string FileName);

    std::string m_Directory;
    bool m_bDontLoad;

public:
    std::string m_Name;
    MorphLanguageEnum m_MainLanguage;
    std::vector<CInnerModel> m_Models;
    const CAgramtab* m_pEngGramTab;
    const CAgramtab* m_pMainGramTab;
    const CDictionary* m_pOborDictionary;

    std::vector<COborot> m_Oborots;
    std::vector<CInnerTermin> m_Termins;
    std::vector<CSynonym> m_SynonymsByConcept;
    std::vector<CSynonym> m_SynonymsByTextEntry;
    std::vector<CRelat> m_Relats;
    std::vector<CInnerSynItem> m_SynItems;
    // (domain, abbreviation) -> termin no
    std::map<std::string, int> m_AbbrForms2TerminNo;

    CThesaurus();
    ~CThesaurus();

    // main methods
    bool ReadThesaurusFromDisk();
    bool ReadRelationsFromDisk();
    bool SetDatabase(std::string DatabaseName);
    bool IsA(uint32_t TextEntryId, std::string ConceptStr) const;
    void QueryEnglishTranslations(uint32_t TextEntryId, std::vector<int>& CurrentEnglishTermins) const;
    // domain: the termins of this former thesaurus only (EThesType), NoneThes: all
    // the ids of all one-word termins of the word
    std::vector<int> GetTerminIdsBySingleWord(std::string WordStr) const;
    int GetTerminIdBySingleWord(std::string WordStr) const;
    thesaurus_concept_set_t QueryTopConcepts(uint32_t TextEntryId) const;
    uint32_t QueryTerminItem(const std::string& ItemStr, std::vector<int>& CurrentTerminItems) const;
    thesaurus_termin_set_t QueryLowerTermins(const std::string& conceptStr, MorphLanguageEnum lang) const;
    int FindAbbr(const std::string& str) const;
    void SetDirectory(std::string directory);
    std::string GetConceptStrById(const thesaurus_concept_t& id) const;
    int GetTerminNoByTextEntryId(long TextEntryId) const;
};
