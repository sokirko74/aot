/////////////////////////////////////////////////////////////////////////////
// Интерпретация связей

#include "StdAfx.h"

void CEngSemStructure::FillVectorOfGramCortegeAndType(std::vector<SGramCortegesAndType>& GramCortegesAndTypeV,
                                                      std::vector<TCortege>& GramCorteges, DictTypeEnum type)
{
    for (int i = 0; i < GramCorteges.size(); i++)
    {
        EGramCortegeType GramType = GetGramCortegeType(GramCorteges[i], type);
        if (GramType == Nothing)
            continue;
        int j = 0;
        for (; j < GramCortegesAndTypeV.size(); j++)
        {
            if (GramCortegesAndTypeV[j].m_Type == GramType)
            {
                SWeightToCortege WeightToCortege;
                WeightToCortege.m_GramCortege = GramCorteges[i];
                GramCortegesAndTypeV[j].m_WeightGramCorteges.push_back(WeightToCortege);
                break;
            }
        }
        if (j >= GramCortegesAndTypeV.size())
        {
            SGramCortegesAndType GramCortegesAndType;
            GramCortegesAndType.m_Type = GetGramCortegeType(GramCorteges[i], type);

            if (GramCortegesAndType.m_Type == Nothing)
                continue;

            SWeightToCortege WeightToCortege;
            WeightToCortege.m_GramCortege = GramCorteges[i];

            GramCortegesAndType.m_WeightGramCorteges.push_back(WeightToCortege);

            GramCortegesAndTypeV.push_back(GramCortegesAndType);
        }
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::GetGramCortegesAndTypeFromRel(std::vector<SGramCortegesAndType>& GramCortegesAndTypeV,
                                                     CEngSemRelation& semRel)
{
    int iEngNode;
    if (semRel.m_bReverseRel)
        iEngNode = semRel.m_TargetNodeNo;
    else
        iEngNode = semRel.m_SourceNodeNo;

    std::vector<TCortege> GramCorteges;
    if (semRel.m_bInterpreted && !semRel.m_Pattern.IsEmpty())
    {
        GramCorteges = semRel.m_Pattern.GetGramCorteges();
        FillVectorOfGramCortegeAndType(GramCortegesAndTypeV, GramCorteges, m_Nodes[iEngNode].GetType());
    }
    else
    {
        SemRelToGramCortegeMap_t::iterator iter;
        iter = m_SemRelToGramCortegeMap.find(semRel.m_Valency.m_RelationStr);
        if (iter != m_SemRelToGramCortegeMap.end())
            GramCortegesAndTypeV = (*iter).second;
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::TranslateOneActant(int iRel, int iEngNode)
{
    CEngSemRelation& semRel = m_Relations[iRel];
    if (semRel.m_bAuxFlag)
        return;
    //
    if (iEngNode != semRel.m_SourceNodeNo)
        return;

    if (m_Nodes[semRel.m_TargetNodeNo].m_NodeType == Copul)
        return;
    //
    int iRusActant = m_Nodes[semRel.m_TargetNodeNo].RusNode;
    if (iRusActant == -1)
        return;
    if (RusStr.GetNode(iRusActant).IsTimeRossNode())
        return;

    int iLexFunRel = FindLexFunctBySemRel(iRel);
    if (iLexFunRel != -1)
    {
        if (m_LexFuncts[iLexFunRel].m_Prep.m_UnitNo != ErrUnitNo)
        {
            semRel.m_SynReal.m_Preps.clear();
            semRel.m_SynReal.m_Preps.push_back(m_LexFuncts[iLexFunRel].m_Prep);
            semRel.m_bAuxFlag = true;
            return;
        }
    }

    const CSemNode& rusActant = RusStr.GetNode(iRusActant);
    bool bTranslated = false;
    bool bTriedLexFunWordPattern = false;

    for (;;)
    {

        /*		if( IsSubj(semRel) )
		{
			if( IsSubjPattern(semRel) )
				semRel.m_SynReal.m_Cortege = semRel.m_Pattern.m_GramCorteges[0];

			semRel.m_GramType = Subj;
			break;
		}
*/
        if ((bTranslated = Rule_TranslateRelWithPrepField(iRusActant, iRel, iEngNode)))
            break;

        if ((semRel.m_Valency.m_RelationStr == "LOK") && (RusStr.GetNode(iRusActant).GetThesDomain() == LocThes))
        {
            if ((semRel.m_RusRel != -1) && RusStr.GetRelation(semRel.m_RusRel)->m_Valency.m_IsAddition &&
                (RusStr.GetRelation(semRel.m_RusRel)->m_Valency.m_UnitNo != ErrUnitNo))
                break;
        }

        std::vector<SGramCortegesAndType> GramCortegesAndTypeV;
        GetGramCortegesAndTypeFromRel(GramCortegesAndTypeV, semRel);

        for (auto& gramCortegesAndTypeV_item : GramCortegesAndTypeV)
        {

            EGramCortegeType type = gramCortegesAndTypeV_item.m_Type;

            switch (type)
            {
            case Subj:
                bTranslated = Rule_TranslateSubj(iRusActant, iRel, gramCortegesAndTypeV_item.GetCorteges(), iEngNode);
                if (bTranslated)
                    semRel.m_GramType = Subj;
                break;

            case PossNp:
                bTranslated = Rule_TranslatePoss(iRusActant, iRel, gramCortegesAndTypeV_item.GetCorteges(), iEngNode);
                if (bTranslated)
                    semRel.m_GramType = PossNp;
                break;

            case NP_attr:
                bTranslated = true;
                semRel.m_Position = "<";
                semRel.m_PosType = FromAlgorithmPosType;
                semRel.m_GramType = NP_attr;
                break;

            case PrepNp:
                bTranslated =
                    Rule_TranslatePrepNounGroup(iRusActant, iRel, gramCortegesAndTypeV_item.GetCorteges(), iEngNode);

                if (bTranslated)
                    semRel.m_GramType = PrepNp;

                break;

            case InfinitiveOrGerundGram:
                bTranslated =
                    Rule_TranslateInfinitive(iRusActant, iRel, gramCortegesAndTypeV_item.GetCorteges(), iEngNode);
                if (bTranslated)
                    semRel.m_GramType = InfinitiveOrGerundGram;
                break;

            case Obj:
                bTranslated = Rule_TranslateObj(iRusActant, iRel, gramCortegesAndTypeV_item.GetCorteges(), iEngNode);
                if (bTranslated)
                    semRel.m_GramType = Obj;
                break;
            }

            if (bTranslated)
                break;
        }

        if (!bTranslated && semRel.m_bInterpreted && !bTriedLexFunWordPattern)
        {
            if (TryToAddNewSemPatternFromLexFunWord(iRel))
            {
                GramCortegesAndTypeV.clear();
                bTriedLexFunWordPattern = true;
                continue;
            }
        }

        break;
    }

    if (bTranslated)
    {
        semRel.m_bAuxFlag = true;
    }
}

/////////////////////////////////////////////////////////////////////////////

EGramCortegeType CEngSemStructure::GetGramCortegeType(std::string& gram_str)
{
    if (gram_str == "subj")
        return Subj;

    if (gram_str == "obj")
        return Obj;

    if ((gram_str.find("+NP") != std::string::npos) || (gram_str == "PREP_PHR"))
        return PrepNp;

    if ((gram_str.find("gerund") != std::string::npos) || (gram_str.find("+inf") != std::string::npos))
        return InfinitiveOrGerundGram;

    if ((gram_str == "NP_poss") || (gram_str == "PN_poss") || (gram_str == "of+NP"))
        return PossNp;

    if (gram_str == "that+sent" || gram_str == "that+subj_clause")
        return SubClause;

    if (gram_str == "NP_attr")
        return NP_attr;

    if (gram_str == "-")
        return Nothing;

    return UnknownGram;
}

/////////////////////////////////////////////////////////////////////////////

EGramCortegeType CEngSemStructure::GetGramCortegeType(TCortege& cortege, DictTypeEnum type)
{
    if (cortege.is_null(0))
        return UnknownGram;
    std::string gram_str = GetItemStr(cortege.GetItem(0), type);
    EGramCortegeType CortegeType = GetGramCortegeType(gram_str);
    if (CortegeType == UnknownGram)
    {
        if (!cortege.is_null(1))
        {
            gram_str = GetItemStr(cortege.GetItem(1), type);
            CortegeType = GetGramCortegeType(gram_str);
        }
    }

    return CortegeType;
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::FillSemRelToGramCortegeMap()
{
    AddSemRelToGramCortege("MULTI", CreateCortege("of+NP", "D_1"));
    SemRelToGramCortegeMap_t::iterator it;
    //отсортируем GF по частоте.
    for (it = m_SemRelToGramCortegeMap.begin(); it != m_SemRelToGramCortegeMap.end(); it++)
        for (auto& rel : (*it).second)
        {
            sort(rel.m_WeightGramCorteges.begin(), rel.m_WeightGramCorteges.end());
        }
}

/////////////////////////////////////////////////////////////////////////////

TCortege CEngSemStructure::CreateCortege(std::string strGX, std::string strDomen)
{
    TCortege cortege;
    auto item_id = GetRoss(Aoss)->GetItemIdByItemStr(strGX, GetRoss(Aoss)->GetDomenNoByDomStr(strDomen.c_str()));
    cortege.SetItem(0, item_id);
    return cortege;
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::AddSemRelToGramCortege(std::string semRel, TCortege cortege)
{
    if (cortege.is_null(0))
        return;

    SGramCortegesAndType GramCortegesAndType;
    std::vector<SGramCortegesAndType> GramCortegesAndTypeVector;
    SemRelToGramCortegeMap_t::iterator it;

    if ((it = m_SemRelToGramCortegeMap.find(semRel)) != m_SemRelToGramCortegeMap.end())
    {
        int i = 0;
        for (; i < (*it).second.size(); i++)
        {
            if ((*it).second[i].m_Type == GetGramCortegeType(cortege, Aoss))
            {
                int p = 0;
                for (; p < (*it).second[i].m_WeightGramCorteges.size(); p++)
                {
                    if ((*it).second[i].m_WeightGramCorteges[p].m_GramCortege.HasEqualItems(cortege))
                    {
                        (*it).second[i].m_WeightGramCorteges[p].m_Weight++;
                        break;
                    }
                }
                if (p == (*it).second[i].m_WeightGramCorteges.size())
                {
                    SWeightToCortege WeightToCortege;
                    WeightToCortege.m_GramCortege = cortege;
                    WeightToCortege.m_Weight = 1;
                    (*it).second[i].m_WeightGramCorteges.push_back(WeightToCortege);
                }
                break;
            }
        }

        if (i >= (*it).second.size())
        {
            SGramCortegesAndType GramCortegesAndType;
            GramCortegesAndType.m_Type = GetGramCortegeType(cortege, Aoss);
            SWeightToCortege WeightToCortege;
            WeightToCortege.m_GramCortege = cortege;
            WeightToCortege.m_Weight = 1;
            GramCortegesAndType.m_WeightGramCorteges.push_back(WeightToCortege);
            (*it).second.push_back(GramCortegesAndType);
        }
    }
    else
    {
        GramCortegesAndType.m_Type = GetGramCortegeType(cortege, Aoss);
        SWeightToCortege WeightToCortege;
        WeightToCortege.m_Weight = 1;
        WeightToCortege.m_GramCortege = cortege;
        GramCortegesAndType.m_WeightGramCorteges.push_back(WeightToCortege);
        GramCortegesAndTypeVector.push_back(GramCortegesAndType);
        m_SemRelToGramCortegeMap[semRel] = GramCortegesAndTypeVector;
    }
}

/////////////////////////////////////////////////////////////////////////////
