#include "stdafx.h"
#include "SemanticRusStructure.h"

void CRusSemStructure::FindPragmaticallyStrongSynRel()
{
    for (long RelNo = 0; RelNo < m_SynRelations.size(); RelNo++)
    {

        // если из узла выходит более двух стрелок с однородным отношением,
        // тогда таким отношениям можно доверять
        if (startswith(m_SynRelations[RelNo].m_SynRelName, "ОДНОР"))
        {
            std::vector<long> Rels;
            GetOutcomingSynRelations(m_SynRelations[RelNo].m_SourceNodeNo, Rels);
            long Count = 0;
            for (long i = 0; i < Rels.size(); i++)
                if (startswith(m_SynRelations[Rels[i]].m_SynRelName, "ОДНОР"))
                    Count++;
            if (Count > 2)
                m_SynRelations[RelNo].m_bPragmaticallyStrong = true;
        };
    }
};

bool CRusSemStructure::IsPragmaticallyStrongSynRel(long RelNo) const
{
    // синтаксис включает частицу ЛИ в группы и проводит к ней стрелку,  чтобы
    // собрать другие группы, как бы игнорируя частицы, например:
    // "Я не знаю, эту ли книгу ты дал мне."
    // но нам нужно выделить "ли" из ПРИЛ_СУЩ, чтобы соединились клаузы.
    if (m_Nodes[m_SynRelations[RelNo].m_TargetNodeNo].IsLemma("ЛИ"))
        return false;

    /*
	сравнитлеьное числитлеьное "больше" может выполнять роль MUA, а не только заполнять  валентсноть QUANTIT	
	*/
    if (m_SynRelations[RelNo].m_SynRelName == "НАР_ЧИСЛ_СУЩ")
    {
        if (m_Nodes[m_SynRelations[RelNo].m_TargetNodeNo].IsWordForm("БОЛЬШЕ") ||
            m_Nodes[m_SynRelations[RelNo].m_TargetNodeNo].IsWordForm("МЕНЬШЕ"))
        {
            return false;
        };
    };

    return !IsWeakSynRel(m_SynRelations[RelNo].m_SynRelName) || m_SynRelations[RelNo].m_bPragmaticallyStrong;
};

void CRusSemStructure::ApplySynStr(long ClauseNo)
{

    try
    {
        for (long j = 0; j < m_Relations.size(); j++)
        {
            for (long l = 0; l < m_SynRelations.size(); l++)
                if (IsPragmaticallyStrongSynRel(l))
                    if ((m_Relations[j].m_TargetNodeNo == m_SynRelations[l].m_SourceNodeNo) &&
                        (m_Relations[j].m_SourceNodeNo == m_SynRelations[l].m_TargetNodeNo))
                    {
                        EraseRelation(j, "from ApplySynStr");
                        j--;
                        break;
                    };
        };

        for (long i = 0; i < GetNodesSize(); i++)
            if (IsInClause(i, ClauseNo) && m_Nodes[i].IsWordContainer())
            {
                std::vector<long> SynRels;
                GetIncomingSynRelations(i, SynRels);

                for (long l = 0; l < SynRels.size(); l++)
                {

                    if (!IsPragmaticallyStrongSynRel(SynRels[l]))
                        continue;

                    std::string SynRelStr = m_SynRelations[SynRels[l]].m_SynRelName;
                    CRelSet R = GetIncomingRelations(i, false);
                    bool RelFound = false;
                    for (long j = 0; j < R.m_RelsCount; j++)
                        if (m_Relations[R.m_Rels[j]].m_SourceNodeNo == m_SynRelations[SynRels[l]].m_SourceNodeNo)
                        {
                            RelFound = true;
                            m_Relations[R.m_Rels[j]].m_SyntacticRelation = m_SynRelations[SynRels[l]].m_SynRelName;
                            R.Erase(j);
                            j--;
                        };

                    DeleteRelSet(R, "from IsPragmaticallyStrongSynRel");
                    if (!RelFound)
                    {
                        if (!m_Nodes[m_SynRelations[SynRels[l]].m_SourceNodeNo].IsWordContainer())
                            continue;

                        std::string SemRelStr;
                        if (SynRelStr == "ЧИСЛ_СУЩ")
                            SemRelStr = "QUANTIT";

                        CRusSemRelation NewRelation(CValency(SemRelStr, A_C), m_SynRelations[SynRels[l]].m_SourceNodeNo,
                                                    i, m_SynRelations[SynRels[l]].m_SynRelName);

                        if (SynRelStr == "ПРИЛ_СУЩ" || SynRelStr == "ЧИСЛ_СУЩ" ||
                            SynRelStr == "ПРИЧ_СУЩ" // можно что-нибудь еще добавить...
                        )
                        {
                            NewRelation.m_bReverseRel = true;
                            NewRelation.m_Valency.m_RelationStr = "PROPERT";
                        }
                        assert(NewRelation.m_SourceNodeNo < m_Nodes.size());
                        assert(NewRelation.m_TargetNodeNo < m_Nodes.size());
                        AddRelation(NewRelation);
                    };
                };
            };
    }
    catch (...)
    {
        ErrorMessage("ApplySynStr");
        throw;
    };
};
