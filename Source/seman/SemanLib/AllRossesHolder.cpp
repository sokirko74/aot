#include "stdafx.h"
#include "AllRossesHolder.h"
#pragma warning(disable : 4355)

CAllRossesHolder::CAllRossesHolder()
    : m_RossDoc(Ross), m_TimeRossDoc(TimeRoss), m_RusOborDoc(OborRoss), m_RusCollocsDoc(CollocRoss), m_EngRossDoc(Aoss),
      m_EngCollocsRossDoc(EngCollocRoss), m_EngOborRossDoc(EngObor), m_ThesRossDoc(OmniRoss) {};

bool CAllRossesHolder::InitHierarchies()
{
    m_HierarchySemRelDoc.m_pRossDoc = &m_RossDoc;
    m_HierarchySemRelDoc.m_Type = SemRel;
    m_HierarchySemRelDoc.MySerialize(false, true);
    m_HierarchySemRelDoc.SetHierarchyTransitiveClosure();

    m_HierarchySemFetDoc.m_pRossDoc = &m_RossDoc;
    m_HierarchySemFetDoc.m_Type = SemFet;
    m_HierarchySemFetDoc.MySerialize(false, true);
    m_HierarchySemFetDoc.SetHierarchyTransitiveClosure();

    return true;
};

CDictionary* CAllRossesHolder::GetRoss(DictTypeEnum Type)
{
    return GetRossHolder(Type)->GetRoss();
};

CStructDictHolder* CAllRossesHolder::GetRossHolder(DictTypeEnum Type)
{
    switch (Type)
    {
    case Ross:
        return &m_RossDoc;
    case TimeRoss:
        return &m_TimeRossDoc;
    case OborRoss:
        return &m_RusOborDoc;
    case CollocRoss:
        return &m_RusCollocsDoc;
    case Aoss:
        return &m_EngRossDoc;
    case EngCollocRoss:
        return &m_EngCollocsRossDoc;
    case EngObor:
        return &m_EngOborRossDoc;
    case FinRoss:
        return &m_ThesRossDoc;
    case OmniRoss:
        return &m_ThesRossDoc;
    case CompRoss:
        return &m_ThesRossDoc;
    case LocRoss:
        return &m_ThesRossDoc;
    };

    throw CExpc("Unknown Ross");
};

const CStructDictHolder* CAllRossesHolder::GetRossHolder(DictTypeEnum Type) const
{
    switch (Type)
    {
    case Ross:
        return &m_RossDoc;
    case TimeRoss:
        return &m_TimeRossDoc;
    case OborRoss:
        return &m_RusOborDoc;
    case CollocRoss:
        return &m_RusCollocsDoc;
    case Aoss:
        return &m_EngRossDoc;
    case EngCollocRoss:
        return &m_EngCollocsRossDoc;
    case EngObor:
        return &m_EngOborRossDoc;
    case FinRoss:
        return &m_ThesRossDoc;
    case OmniRoss:
        return &m_ThesRossDoc;
    case CompRoss:
        return &m_ThesRossDoc;
    case LocRoss:
        return &m_ThesRossDoc;
    };

    throw CExpc("Unknown Ross");
};

void setbackslash(std::string& s)
{
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] == '\\')
            s[i] = '/';
}

DictTypeEnum CAllRossesHolder::GetRegisteredRossId(std::string FileName) const
{
    setbackslash(FileName);
    MakeLower(FileName);
    for (int i = 0; i < NoneRoss; i++)
    {
        std::string path = GetRossPath((DictTypeEnum)i);
        setbackslash(path);
        MakeLower(path);
        if (path == FileName)
            return (DictTypeEnum)i;
    }
    return NoneRoss;
}

DictTypeEnum CAllRossesHolder::GetTypeByRossHolder(const CStructDictHolder* pHolder) const
{
    return pHolder->GetRossType();
};

void CAllRossesHolder::Initialize()
{
    for (int i = Ross; i < NoneRoss; i++)
    {
        DictTypeEnum RossId = (DictTypeEnum)i;
        // one ROSS of the merged thesaurus
        if ((RossId == LocRoss) || (RossId == FinRoss) || (RossId == CompRoss))
            continue;
        CStructDictHolder* RossHolder = GetRossHolder(RossId);
        if (!RossHolder->LoadStructDict(GetRossPath(RossId), m_bDontLoadExamples))
            throw CExpc("Cannot load " + GetRossPath(RossId));
    }

    m_LastUpdateTime = 1;
}
