
#include "StdAfx.h"

/////////////////////////////////////////////////////////////////////////////
// Выдает вектор дочерних нод с отслеживанием уникальности
void CEngSemStructure::GetChildNodes(int iNode, std::vector<long>& nodes) const
{
    std::vector<long> outRels;
    GetOutcomingRelations(iNode, outRels);
    if (outRels.size() < 1)
        return;
    for (const auto& outRel : outRels)
    {
        if (m_Nodes[m_Relations[outRel].m_SourceNodeNo].m_ClauseNo !=
            m_Nodes[m_Relations[outRel].m_TargetNodeNo].m_ClauseNo)
            continue;
        nodes.push_back(m_Relations[outRel].m_TargetNodeNo);
        GetChildNodes(m_Relations[outRel].m_TargetNodeNo, nodes);
    }
    sort(nodes.begin(), nodes.end());
    std::vector<long>::iterator it = unique(nodes.begin(), nodes.end());
    int bad = nodes.size() - (it - nodes.begin());
    for (int i = 0; i < bad; i++)
        nodes.pop_back();
}

/////////////////////////////////////////////////////////////////////////////
// Выдает вектор узлов для корневых алгоритмов

void CEngSemStructure::GetAlgNodes(std::vector<long>& nodes) const
{
    nodes.clear();

    for (int i = 0; i < m_Nodes.size(); i++)
    {
        std::vector<long> inRels;
        GetIncomingRelations(i, inRels, false);
        bool bOk = true;
        for (const auto& inRel : inRels)
        {
            int iSrc = m_Nodes[m_Relations[inRel].m_SourceNodeNo].m_ClauseNo;
            int iTrg = m_Nodes[m_Relations[inRel].m_TargetNodeNo].m_ClauseNo;
            if (iSrc == iTrg)
            {
                bOk = false;
                break;
            }
        }
        if (bOk)
            nodes.push_back(i);
    }
}

bool CEngSemStructure::HasStringInGF(int node_no, std::string gf_str) const
{
    long UnitNo = m_Nodes[node_no].GetUnitNo();
    DictTypeEnum type = m_Nodes[node_no].GetType();

    if ((UnitNo == ErrUnitNo) || (type == NoneRoss))
        return false;
    std::vector<TCortege> corteges;
    GetRossHolder(type)->GetFieldValues(std::string("GF"), UnitNo, corteges);

    if (corteges.empty())
        return false;

    for (int i = 0; i < 10; ++i)
    {
        if (corteges[0].is_null(i))
        {
            break;
        }
        std::string strVal = GetItemStr(corteges[0].GetItem(i), type);
        if (strVal.find(gf_str) != std::string::npos)
            return true;
    }

    return false;
}

bool CEngSemStructure::HasNeg(int node_no) const
{
    return HasStringInGF(node_no, "Neg");
}

bool CEngSemStructure::HasQuest(int node_no) const
{
    return HasStringInGF(node_no, "Quest");
}

/////////////////////////////////////////////////////////////////////////////
// ChangeNegWord() меняет отрицательное слово на положительное по LF

void CEngSemStructure::ChangeNegWord(int iEngNode)
{
    if (m_Nodes[iEngNode].GetType() == NoneRoss)
        return;

    std::vector<CLexicalFunctionField> LexFuncts;
    GetRossHolder(m_Nodes[iEngNode].GetType())
        ->GetLexFuncts(m_Nodes[iEngNode].GetUnitNo(), LexFuncts, EngObor, GetRossHolder(EngObor));

    for (const auto& lexFunct : LexFuncts)
    {
        if (lexFunct.m_LexFunct == "Anti")
        {
            std::string UnitStr = lexFunct.m_Lemma;
            MakeLower(UnitStr);
            BYTE MeanNum = (lexFunct.m_MeanNum != -1) ? lexFunct.m_MeanNum : 1;
            uint16_t UnitNo = GetRoss(m_Nodes[iEngNode].GetType())->LocateUnit(UnitStr.c_str(), MeanNum);
            if (UnitNo == ErrUnitNo)
                continue;
            CDictUnitInterp interp;
            interp.m_DictType = m_Nodes[iEngNode].GetType();
            interp.m_UnitNo = UnitNo;
            CEngSemNode newNode = m_Nodes[iEngNode];
            newNode.m_Words.clear();
            CreateEnglNode(interp, newNode, RusStr.GetNode(m_Nodes[iEngNode].RusNode));
            m_Nodes[iEngNode] = newNode;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// создает #oneself - "он написал себе письмо"
// см. "l:\documents\one's и oneself"

void CEngSemStructure::CreateOneselfNodes()
{
    // создание
    for (int i = 0; i < m_Nodes.size(); i++)
    {
        for (int k = 0; k < m_Nodes[i].m_Words.size(); k++)
        {
            if (m_Nodes[i].m_Words[k].m_OneselfStr.empty())
                continue;

            CEngSemNode newNode;
            CRossInterp OneselfInterp(Aoss, GetRoss(Aoss)->LocateUnit(m_Nodes[i].m_Words[k].m_OneselfStr.c_str(), 1));
            CreateSimpleEnglNodeWithInterp(OneselfInterp, newNode);

            newNode.RusNode = -1;
            newNode.m_ClauseNo = m_Nodes[i].m_ClauseNo;

            long wNo = m_Nodes[i].GetMinWordNo() + 1;
            FreeWordNo(wNo);
            newNode.m_Words[0].m_WordNo = wNo;

            m_Nodes.push_back(newNode);

            CEngSemRelation newRel(CValency("#oneself", A_C, GetRossHolder(Aoss)), i, m_Nodes.size() - 1, "obj");
            m_Relations.push_back(newRel);
        }
    }

    // проведение доп. связи THESAME
    for (int NodeNo = 0; NodeNo < m_Nodes.size(); NodeNo++)
    {
        if (!(m_Nodes[NodeNo].IsPrimitive()) ||
            !((m_Nodes[NodeNo].m_Words[0].m_Lemma == "#oneself") || (m_Nodes[NodeNo].m_Words[0].m_Lemma == "#one's")))
            continue;

        // если в русской структуре в отношениях были прописана стрелка DEGREE ( пассивная валентность "сам"),
        // тогда нужно взять эту стрелку и успокоиться
        // например,  "сам он этого не сделает"
        if (m_Nodes[NodeNo].RusNode != -1)
        {
            std::vector<long> Rels;
            RusStr.GetIncomingRelations(m_Nodes[NodeNo].RusNode, Rels, false);
            long i = 0;
            for (; i < Rels.size(); i++)
                if ((RusStr.GetRelation(Rels[i])->m_bReverseRel) &&
                    (RusStr.GetRelation(Rels[i])->m_Valency.m_RelationStr == "DEGREE"))
                    break;

            if (i < Rels.size())
            {
                long parent = GetEngNodeByRusNode(RusStr.GetRelation(Rels[i])->m_SourceNodeNo);
                if (parent != -1)
                    m_DopRelations.push_back(CEngSemRelation(CValency("THESAME", A_C), NodeNo, parent, ""));
                continue;
            };
        };

        if (GetEquNode(NodeNo) != -1)
            continue;
        // в противном случае, нужно  искать узел, у которого  есть субъектная стрелка
        int parent = NodeNo;
        // есть ли среди хозяев узла хотя бы один инфинитив
        bool bHasParentInfinitive = false;
        while (true)
        {
            std::vector<long> Rels;
            GetIncomingRelations(parent, Rels);
            if (Rels.size() == 0)
                break;
            int rel = Rels[0];
            parent = m_Relations[rel].m_SourceNodeNo;
            bHasParentInfinitive |= is_infinitive(m_Nodes[parent].GetTense());

            // ищем первый узел, у которго есть субъектная стрелка доходим до первого не инфинитива
            if (GetSubj(parent) != -1)
                break;
        }

        if (parent != NodeNo)
        {
            long AntecedentNodeNo = GetSubj(parent);
            if (bHasParentInfinitive)
            {
                std::vector<long> Rels;
                GetOutcomingRelations(parent, Rels);
                for (const auto& rel : Rels)
                    if ((m_Relations[rel].m_Valency.m_RelationStr == "C-AGENT") ||
                        (m_Relations[rel].m_Valency.m_RelationStr == "OBJ") ||
                        (m_Relations[rel].m_Valency.m_RelationStr == "ADR"))
                        if (IsObjPattern(m_Relations[rel]))
                            if ((m_Nodes[m_Relations[rel].m_TargetNodeNo].GetGrammemsRich() & _QM(eAnimative)) ||
                                HasSemFet(m_Nodes[m_Relations[rel].m_TargetNodeNo], "ANIM"))
                                AntecedentNodeNo = m_Relations[rel].m_TargetNodeNo;
            }

            if (AntecedentNodeNo != -1)
                m_DopRelations.push_back(CEngSemRelation(CValency("THESAME", A_C), NodeNo, AntecedentNodeNo, ""));
        }
    }
}

/*
 RefineEngCollocPreps()
 при наличии PREP = устанавливает этот предлог а все иное стирает
 PREP(i) игнорируются.
 Предполагается, что словосочетания еще не были разделены на разные узлы.
*/

void CEngSemStructure::RefineEngCollocPreps()
{
    for (int i = 0; i < m_Nodes.size(); i++)
    {
        DictTypeEnum type = m_Nodes[i].GetType();
        if (type != EngCollocRoss)
            continue;
        int unit = m_Nodes[i].GetUnitNo();
        std::vector<TCortege> vec;
        for (int j = GetRoss(type)->GetUnitStartPos(unit); j <= GetRoss(type)->GetUnitLastPos(unit); j++)
        {
            TCortege C = GetRossHolder(type)->GetCortegeCopy(j);
            if (C.m_BracketLeafId > 0)
                continue;
            if (C.m_LeafId > 0)
                continue;
            std::string field = GetRoss(type)->Fields[C.m_FieldNo].FieldStr;
            if (field == "PREP")
            {
                vec.push_back(C);
                break;
            }
        }
        if (vec.size() < 1)
            continue;
        std::string value = GetCortegeStr(type, vec[0]);
        if (value == "-")
            m_Nodes[i].m_SynReal.m_Preps.clear();
        else
            SetSimpleEngPrep(value, i, -1);

        std::vector<long> inRels;
        GetIncomingRelations(i, inRels, false);
        for (const auto& inRel : inRels)
        {
            if (m_Relations[inRel].m_Valency.m_RelationStr != "THESAME")
            {
                if (value == "-")
                    m_Relations[inRel].m_SynReal.m_Preps.clear();
                else
                    SetSimpleEngPrep(value, -1, inRel);
                break;
            }
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// RefineComparativeMNAwithPreps()
// разрешает ситуацию с ComparativeMNA и добавляет than

void CEngSemStructure::RefineComparativeMNAwithPreps()
{
    PrintRelations();
    for (int i = 0; i < m_Nodes.size(); i++)
    {
        if (m_Nodes[i].m_NodeType != MNA)
            continue;
        int iRusNode = m_Nodes[i].RusNode;
        if (iRusNode == -1)
            continue;
        int iSemMainWord = RusStr.GetNode(iRusNode).m_MainWordNo;
        if (iSemMainWord == -1)
            continue;
        const CSemNode& rusNode = RusStr.GetNode(iRusNode);
        if (!rusNode.GetWord(iSemMainWord).HasOneGrammem(rComparative))
            continue;

        if (m_Nodes[i].m_NodeType = SimpleNode)
            continue;

        std::vector<long> outRelsRaw;
        GetOutcomingRelations(i, outRelsRaw);

        std::vector<long> outRels;
        for (const auto& outRelsRaw_item : outRelsRaw)
        {
            if (m_Relations[outRelsRaw_item].m_Valency.m_RelationStr == "" &&
                m_Relations[outRelsRaw_item].m_SyntacticRelation == "")
            {
                outRels.push_back(outRelsRaw_item);
            }
        }

        if (outRels.size() < 1)
            continue;

        int iRelThan = outRels[0];
        int iWord0 = RusStr.GetNode(m_Nodes[m_Relations[iRelThan].m_TargetNodeNo].RusNode).GetMinWordNo();
        for (int k = 1; k < outRels.size(); k++)
        {
            int iWord1 = RusStr.GetNode(m_Nodes[m_Relations[outRels[k]].m_TargetNodeNo].RusNode).GetMinWordNo();
            if (iWord1 > iWord0)
            {
                iRelThan = outRels[k];
                iWord0 = iWord1;
            }
        }

        m_Relations[iRelThan].m_Position = ">";
        m_Relations[iRelThan].m_PosType = FromAlgorithmPosType;
        SetSimpleEngPrep("than", m_Relations[iRelThan].m_TargetNodeNo, iRelThan);
    }
}

/////////////////////////////////////////////////////////////////////////////
// RefineAttributiveComparative()
// "он сделал лучший выбор, чем брат" -> "he made a better choice than the brother": the full-form comparative
// (seman BuildOutcomingOf_CHEM_Obor) has an unnamed relation to the word after "чем"; in English the "than"-group
// follows the noun of the adjective

void CEngSemStructure::RefineAttributiveComparative()
{
    for (int i = 0; i < m_Nodes.size(); i++)
    {
        if (m_Nodes[i].m_NodeType == MNA || m_Nodes[i].RusNode == -1)
            continue;
        const CSemNode& rusNode = RusStr.GetNode(m_Nodes[i].RusNode);
        if (rusNode.m_MainWordNo == -1 || !rusNode.GetWord(rusNode.m_MainWordNo).HasPOS(ADJ_FULL) ||
            !rusNode.HasOneGrammem(rComparative) || (rusNode.GetGrammems() & rAllCases) == 0)
            // a declinable comparative only ("лучший"), "золото дороже бронзы" is predicative
            continue;
        std::vector<long> inRels;
        GetIncomingRelations(i, inRels, false);
        if (inRels.size() != 1)
            continue;
        std::vector<long> outRels;
        GetOutcomingRelations(i, outRels);
        for (long r : outRels)
        {
            CEngSemRelation& R = m_Relations[r];
            if (R.m_Valency.m_RelationStr != "" || (R.m_SyntacticRelation != "" && R.m_SyntacticRelation != "ЧЕМ"))
                continue;
            R.m_SourceNodeNo = m_Relations[inRels[0]].m_SourceNodeNo;
            R.m_Position = ">";
            R.m_PosType = FromAlgorithmPosType;
            SetSimpleEngPrep("than", R.m_TargetNodeNo, r);
            break;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// RefineUnknownRelsSynRel()

void CEngSemStructure::RefineUnknownRelsSynRel()
{
    for (auto& relation : m_Relations)
    {
        int iSrc = m_Nodes[relation.m_SourceNodeNo].m_ClauseNo;
        int iTrg = m_Nodes[relation.m_TargetNodeNo].m_ClauseNo;
        if (iSrc != iTrg)
            continue;
        if (relation.m_bInterpreted)
            continue;
        if (relation.m_SynReal.m_Preps.empty())
            continue;
        if (!relation.m_Position.empty())
            continue;
        relation.m_SyntacticRelation = "indir_obj";
    }
}

/////////////////////////////////////////////////////////////////////////////
// CorrectNodeNumByRelNum()

void CEngSemStructure::CorrectNodeNumByRelNum()
{
    for (int i = 0; i < m_Relations.size(); i++)
    {
        int iSrc = m_Nodes[m_Relations[i].m_SourceNodeNo].m_ClauseNo;
        int iTrg = m_Nodes[m_Relations[i].m_TargetNodeNo].m_ClauseNo;
        if (iSrc != iTrg)
            continue;
        if (!m_Relations[i].m_bInterpreted)
            continue;

        int iNode1, iNode2;
        if (m_Relations[i].m_bReverseRel)
        {
            iNode1 = m_Relations[i].m_TargetNodeNo;
            iNode2 = m_Relations[i].m_SourceNodeNo;
        }
        else
        {
            iNode1 = m_Relations[i].m_SourceNodeNo;
            iNode2 = m_Relations[i].m_TargetNodeNo;
        }

        CEngSemNode& Node1 = m_Nodes[iNode1];
        CEngSemNode& Node2 = m_Nodes[iNode2];

        if (Node2.GetType() != NoneRoss && Node2.GetUnitNo() != ErrUnitNo &&
            GetRossHolder(Node2.GetType())->HasFieldValue("RESTR", "ед", Node2.GetUnitNo()))
        {
            if (Node1.m_MainWordNo != -1 && Node1.m_Words[Node1.m_MainWordNo].m_Lemma == "many")
            {
                CEngSemNode newNode;
                CreateSimpleEnglNodeByOldNode("much", newNode, 0, false, Node1);
                m_Nodes[iNode1] = newNode;
            }
        }
        else
        {
            if (m_Nodes[iNode2].m_MainWordNo == -1)
                continue;
            CEngSemWord& word = m_Nodes[iNode2].m_Words[m_Nodes[iNode2].m_MainWordNo];

            if (IsGramFet(m_Relations[i], "NP_sg"))
            {
                word.SetFormGrammems((word.GetFormGrammems() & ~eAllNumbers) | _QM(eSingular));
                continue;
            }
            if (IsGramFet(m_Relations[i], "NP_pl"))
            {
                word.SetFormGrammems((word.GetFormGrammems() & ~eAllNumbers) | _QM(ePlural));
                continue;
            }
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// ApplyALG_AL1()
// обработка пассивных глаголов

void CEngSemStructure::ApplyALG_AL1(int iEngNode)
{
    if (m_Nodes[iEngNode].m_MainWordNo == -1)
        return;
    int iRusNode = m_Nodes[iEngNode].RusNode;
    if (iRusNode == -1)
        return;
    if (!RusStr.GetNode(iRusNode).IsPassiveVerb())
        return;

    // если слову приписан алгоритм AL1, тогда пассивизацию  делать не надо
    // Дверь открылась -> The door opened
    if (HasALG(m_Nodes[iEngNode].GetType(), m_Nodes[iEngNode].GetUnitNo(), "AL1"))
        return;

    if (m_Nodes[iEngNode].m_MainWordNo == -1)
        return;

    CEngSemWord& engWord = m_Nodes[iEngNode].m_Words[m_Nodes[iEngNode].m_MainWordNo];
    engWord.m_bMorphologicalPassiveForm = true;
}

/////////////////////////////////////////////////////////////////////////////
// CompareCortegeItems()
// это появилось из-за ">> Х! : ИГ"

bool CEngSemStructure::CompareCortegeItems(const CStructDictHolder* RossHolder, const TCortege& X,
                                           const TCortege& Y) const
{
    int iX = 0;
    while (RossHolder->IsPosition(X.GetItem(iX)) && iX < 10)
        iX++;
    int iY = 0;
    while (RossHolder->IsPosition(Y.GetItem(iY)) && iY < 10)
        iY++;

    // the end of X is checked first: the items of Y after its end are not defined (a position shifts them,
    // "> X! : Р_мн" of мало 1 against "X! : Р_мн" of EGF1)
    while (iX < 10 && iY < 10)
    {
        if (X.is_null(iX))
            break;

        if (X.GetItem(iX) != Y.GetItem(iY))
            return false;

        iX++;
        iY++;
    }

    return true;
}

/////////////////////////////////////////////////////////////////////////////
