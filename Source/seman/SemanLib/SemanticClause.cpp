#include <numeric>
#include "stdafx.h"
#include "SemanticRusStructure.h"
#include "HierarchyHolder.h"

// ===== Примитивы работы с клаузой

//создаеь одно межклаузное отношение между ClauseNo1 и ClauseNo2
bool CRusSemStructure::CreateClauseRelation(long ClauseRuleNo, long ClauseNo1, long ClauseNo2, CValency V,
                                            long TargetNodeNo, CDictUnitInterp Conj, long SourceNodeNo)
{
    if (SourceNodeNo == -1)
    {

        std::vector<long> Nodes1;
        GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);

        // если два узла, то считаем, что на первом месте стоит союз, который мы пропускаем
        if (Nodes1.size() == 2)
            SourceNodeNo = Nodes1[1];
        else if (Nodes1.size() != 1)
            return false;
        else
            SourceNodeNo = Nodes1[0];
    };

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() == 2)
    {

        std::vector<long>::iterator It = find(Nodes2.begin(), Nodes2.end(), TargetNodeNo);
        if (It == Nodes2.end())
            return false;
        Nodes2.erase(It);
        AddRelation(CRusSemRelation(V, SourceNodeNo, Nodes2[0], ""));
        m_Nodes[TargetNodeNo].m_bToDelete = true;
    }
    else if (Nodes2.size() == 1)
    {
        AddRelation(CRusSemRelation(V, SourceNodeNo, TargetNodeNo, ""));
    }
    else
        return false;

    m_Relations.back().m_SynReal.m_Conj = Conj;
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    return true;
};

long CRusSemStructure::GetClauseRelationCount()
{

    long Result = 0;

    for (const auto& relation : m_Relations)
        if (IsRelBetweenClauses(relation))
            Result++;

    return Result;
};

bool CRusSemStructure::IsEmptyClause(long ClauseNo) const
{
    for (long i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo))
            return false;

    return true;
};

void CRusSemStructure::DelClause(long ClauseNo)
{
    for (long i = 0; i < m_Nodes.size(); i++)
    {
        if (m_Nodes[i].m_ClauseNo > ClauseNo)
            m_Nodes[i].m_ClauseNo--;
        else if (m_Nodes[i].m_ClauseNo == ClauseNo)
            DelNode(i);
    };
    // сдвиг индекса в векторе m_SynClauseRels
    for (long k = 0; k < m_SynClauseRels.size(); k++)
    {

        if ((m_SynClauseRels[k].m_TargetNodeNo == ClauseNo) || (m_SynClauseRels[k].m_SourceNodeNo == ClauseNo))
        {
            m_SynClauseRels.erase(m_SynClauseRels.begin() + k);
            k--;
            continue;
        };

        if (m_SynClauseRels[k].m_SourceNodeNo > ClauseNo)
            m_SynClauseRels[k].m_SourceNodeNo--;
        if (m_SynClauseRels[k].m_TargetNodeNo > ClauseNo)
            m_SynClauseRels[k].m_TargetNodeNo--;
    };
    m_Clauses.erase(m_Clauses.begin() + ClauseNo);
};

void CRusSemStructure::DeleteEmptyClauses()
{
    // удаляем все пустые клаузы
    for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
        if (IsEmptyClause(ClauseNo))
        {
            DelClause(ClauseNo);
            ClauseNo--;
        };
};

bool CRusSemStructure::ClauseHasCompAdj(long ClauseNo) const
{
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo) && (IsCompAdjForCHEM(i) || HasSynRelation(i, "АНАТ_СРАВН") ||
                                        (HasRichPOS(i, NUMERAL) && m_Nodes[i].HasOneGrammem(rComparative))))
            return true;

    return false;
};

bool CRusSemStructure::ClauseHasChem(long ClauseNo) const
{
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo) && m_Nodes[i].IsPrimitive() && (m_Nodes[i].m_Words[0].m_Lemma == "ЧЕМ"))
            return true;

    return false;
};

bool CRusSemStructure::ClauseHasNegation(long ClauseNo) const
{
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo) && m_Nodes[i].IsPrimitive() && (m_Nodes[i].m_Words[0].m_Lemma == "НЕ"))
            return true;

    return false;
};

bool CRusSemStructure::ClauseHasNegationInVerb(long ClauseNo) const
{
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo) && m_Nodes[i].IsPrimitive() && m_Nodes[i].HasRelOperator("НЕ") &&
            IsVerbForm(m_Nodes[i]))
            return true;

    return false;
};

bool CRusSemStructure::IsConnectedClause(size_t ClauseNo)
{
    int LastNodeNo = -1;
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (m_Nodes[i].IsWordContainer())
        {
            m_Nodes[i].m_bReached = !IsInClause(i, ClauseNo);
            if (!m_Nodes[i].m_bReached)
                LastNodeNo = i;
        };

    if (LastNodeNo == -1)
        return true;

    dfs((size_t)LastNodeNo, false);

    for (const auto& node : m_Nodes)
        if (node.IsWordContainer())
            if (!node.m_bReached)
                return false;

    return true;
};

void CRusSemStructure::GetClauseRootsWithoutDeleted(size_t ClauseNo, std::vector<long>& Nodes) const
{
    Nodes.clear();
    // проходим по всем узлам и добавляем узлы, в которые не входит ни одно связи
    for (size_t i = m_Clauses[ClauseNo].m_BeginNodeNo; i < m_Clauses[ClauseNo].m_EndNodeNo; i++)
        if (m_Nodes[i].m_IncomRelsCount == 0)
            if (!m_Nodes[i].m_bToDelete)
                Nodes.push_back(i);

    /*проходим по всем связям, если связь идет от узла, которые помечен на удаление,
	тогда,  и идет в узел, в который входит только одна связь - тогда это вершина
	*/
    for (const auto& relation : m_Relations)
        if (!m_Nodes[relation.m_TargetNodeNo].m_bToDelete)
            if (m_Nodes[relation.m_SourceNodeNo].m_bToDelete)
                if (IsInClause(relation.m_TargetNodeNo, ClauseNo))
                    if (m_Nodes[relation.m_TargetNodeNo].m_IncomRelsCount == 1)
                        Nodes.push_back(relation.m_TargetNodeNo);
};

/*
 "Если они не сработают и ничего не случится, или вы получите еще одно приглашение от emacs в нижней строке экрана, попробуйте нажать control-g."
 когда проверяется связь между второй и третьей клаузами, вторая уже
 присоединена к первой, поэтому у нее нет вершины. Значит
 GetClauseRootsWithoutDeleted на вторую клаузу будет выдавать ноль вершин, а нам нужно,
 чтобы он выдал "случиться"

*/
void GetRootsWithoutDeletedOrSyntaxTop(const CRusSemStructure& R, long ClauseNo, std::vector<long>& Nodes)
{
    R.GetClauseRootsWithoutDeleted(ClauseNo, Nodes);
    if (Nodes.size() == 0)
    {
        if (R.m_Clauses[ClauseNo].m_ClauseSyntaxTop != -1)
        {
            Nodes.push_back(R.m_Clauses[ClauseNo].m_ClauseSyntaxTop);
        };
    };
};

// the root of a clause which is not connected: the syntax top of the clause if it is a root, otherwise the last root
static long GetMainRoot(const CRusSemStructure& R, long ClauseNo, const std::vector<long>& Nodes)
{
    long top = R.m_Clauses[ClauseNo].m_ClauseSyntaxTop;
    if ((Nodes.size() > 1) && (top != -1) && (std::find(Nodes.begin(), Nodes.end(), top) != Nodes.end()))
        return top;
    return Nodes.empty() ? -1 : Nodes.back();
}

// ============ Правила соединения клауз ==================

bool CRusSemStructure::TryClauseSubordConj(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    /*
	"мне об этом сказали, и хоть я не огорчился особо, все бросились меня утешать"
	Здесь союз "и" превращается в слот m_bHasParticleConjAnd и удаляется, поэтому формально
	это высказваение эквивалентно
	"мне об этом сказали, хоть я не огорчился особо, все бросились меня утешать"
	Если клауза, которая должна подчиниться, стоит справа (нормальный порядок), тогда
	если у нее выставлен слот m_bHasParticleConjAnd, тогда
	*/
    if (m_Clauses[ClauseNo2].m_bHasParticleConjAnd)
        if (ClauseNo1 < ClauseNo2)
            return false;

    const CDictUnitInterp* Conj = GetSubordConjFromTheBegining(ClauseNo2);
    if (Conj == 0)
        return false;
    CValency V = GetSemRelOfPrepOrConj(*Conj);

    // для "что" есть отдельное правило
    long NodeNo = FindFirstNode(ClauseNo2);
    if (NodeNo == -1)
        return 0;
    assert(m_Nodes[NodeNo].m_Words.size() > 0);
    if (m_Nodes[NodeNo].m_Words[0].m_Lemma == "ЧТО")
        return false;

    // получение вершины второй клаузы, сравниваем ее граммемы и часть речи с GF2 союза
    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 2)
        return false;
    CSemPattern P;
    P.InitSemPattern(GetRossHolder(Conj->m_DictType), Conj->m_UnitNo, 2, 0);
    if (!P.LoadGramFromDict())
        return false;

    long l = 0;
    for (; l < P.GetGramCorteges().size(); l++)
    {
        std::string SynRel = P.GetSynRelStr(l);

        if ((SynRel == "инф") && IsInfinitiveOrMNAInfinitive(Nodes2[1]))
            break;

        if ((SynRel == "ГГ_прш") && m_Nodes[Nodes2[1]].HasOneGrammem(rPastTense))
            break;

        if ((SynRel == "ПРОП") || (SynRel == "ГГ"))
            break;
    };

    if (l == P.GetGramCorteges().size())
        return false;

    return CreateClauseRelation(ClauseRuleNo, ClauseNo1, ClauseNo2, V, FindFirstNode(ClauseNo2), *Conj);
}

/*
если в главной клаузе непосредственно перед запятой стоит слово ТОТ (в среднем роде),
заполняющее некоторую валентность предиката главной клаузы, то надо уничтожить узел ТОТ,
а валентность, которую он заполнял, надо заполнить вершиной подчиненной клаузы,
и  между вершинами клауз провести отношение,  записанное в статье союза.
Например: Я помню о том, что ты ушел

*/
bool CRusSemStructure::TryClauseCHTO_TOT_Dop(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{

    const CDictUnitInterp* Conj = GetSubordConjFromTheBegining(ClauseNo2);
    if (Conj == 0)
        return false;

    // проверка, что это "что"
    long NodeNo = FindFirstNode(ClauseNo2);
    if (NodeNo == -1)
        return 0;
    if (!m_Nodes[NodeNo].IsLemma("ЧТО"))
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 2)
        return false;

    // ищем ТОТ контактно слева
    long i = m_Clauses[ClauseNo1].m_EndNodeNo - 1;

    for (; i >= m_Clauses[ClauseNo1].m_BeginNodeNo; i--)
        if (m_Nodes[i].IsWordContainer())
            break;

    if (i < m_Clauses[ClauseNo1].m_BeginNodeNo || !m_Nodes[i].IsLemma("ТОТ") || !m_Nodes[i].HasOneGrammem(rNeutrum))
        return false;

    std::vector<long> Rels;
    GetIncomingInClauseRelations(i, Rels);
    if (Rels.size() != 1)
        return false;
    CValency V = m_Relations[Rels[0]].m_Valency;
    if ((m_Relations[Rels[0]].m_Valency.m_RelationStr != "CONTEN")   // "я знаю то, что ты ушел"
        && (m_Relations[Rels[0]].m_Valency.m_RelationStr != "THEME") // "я знаю о том, что ты ушел"
        && (m_Relations[Rels[0]].m_Valency.m_RelationStr != "OBJ")   // "я вижу то, что ты ушел"
    )
        return false;
    /*
	предыдущее условие введено  для того, чтобы это правило не работало на фразе
	"он помнит очень мало из того, что прочитал"
	"помнить из чего-то "  может стать валентностью, но никогда не будет THEME или CONTEN.  */
    m_Nodes[i].m_bToDelete = true;

    // the clause fills the valency of the host of "то", not of the clause root ("поддерживал миф о том, что": МИФ)
    return CreateClauseRelation(ClauseRuleNo, ClauseNo1, ClauseNo2, V, NodeNo, *Conj, m_Relations[Rels[0]].m_SourceNodeNo);
}

bool CRusSemStructure::TryClauseParenthesis(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    long i = 0;
    for (; i < m_SynClauseRels.size(); i++)
        if ((m_SynClauseRels[i].m_SynRelName == "ВВОДН_КЛАУЗА") && (m_SynClauseRels[i].m_SourceNodeNo == ClauseNo1) &&
            (m_SynClauseRels[i].m_TargetNodeNo == ClauseNo2))
            break;

    if (i == m_SynClauseRels.size())
        return false;

    std::vector<long> Nodes1;
    GetRootsWithoutDeletedOrSyntaxTop(*this, ClauseNo1, Nodes1);
    if (Nodes1.size() > 1)
    {
        // the host clause is not connected ("Вместе с тем, доступ нельзя назвать дешевым и общедоступным" with a
        // free coordination): the parenthesis goes to the root of the tree of the syntax top of the clause
        long Top = m_Clauses[ClauseNo1].m_ClauseSyntaxTop;
        for (size_t k = 0; Top != -1 && k < m_Nodes.size(); k++)
        {
            CRelSet R = GetIncomingRelations(Top, false);
            if (R.m_RelsCount == 0)
                break;
            Top = m_Relations[R.m_Rels[0]].m_SourceNodeNo;
        }
        if (!_find(Nodes1, Top))
            return false;
        Nodes1.assign(1, Top);
    }
    if (Nodes1.size() != 1)
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 1)
        return false;

    AddRelation(CRusSemRelation(CValency("МСДЛ", A_C), Nodes1[0], Nodes2[0], "ВВОДН"));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    /*
	для того чтоыб правильно работала функция FindSemFetAgree,
	нужно выставить m_bSaveIsParenthesis
	*/
    m_Nodes[Nodes2[0]].m_bSaveIsParenthesis = true;

    return true;
};

/*
  Процедура обрабатывает клаузу типа НСО
  Например: "приостановить разорительную для меня реформу"
*/

bool CRusSemStructure::TryClauseNSO(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    long i = 0;
    for (; i < m_SynClauseRels.size(); i++)
        if ((m_SynClauseRels[i].m_SynRelName == "ПРИЛ_СУЩ") && (m_SynClauseRels[i].m_SourceNodeNo == ClauseNo1) &&
            (m_SynClauseRels[i].m_TargetNodeNo == ClauseNo2))
            break;

    if (i == m_SynClauseRels.size())
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 1)
        return false;

    /*
	ищем первое существительное справа в клаузе 1, согласованное с вершиной НСО
	*/
    long NodeNo = m_Clauses[ClauseNo1].m_BeginNodeNo;
    for (; NodeNo < m_Clauses[ClauseNo1].m_EndNodeNo; NodeNo++)
        if (!m_Nodes[NodeNo].IsAbstract())
            if (m_Nodes[Nodes2[0]].GetMinWordNo() < m_Nodes[NodeNo].GetMinWordNo())
                // an adjective of the noun agrees too ("ввозимой из других стран вычислительной техникой")
                if (!HasRichPOS(NodeNo, ADJ_FULL) && !HasRichPOS(NodeNo, PARTICIPLE) && FullGleiche(NodeNo, Nodes2[0]))
                    break;
    if (NodeNo == m_Clauses[ClauseNo1].m_EndNodeNo)
        return false;

    AddRelation(CRusSemRelation(CValency("PROPERT", A_C), NodeNo, Nodes2[0], "НСО"));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    return true;
};

const CConj SimpleCoordConj[] = {
    {"И", "", "AND"}, {"А", "", "BUT"}, {"ТОЧНО", "", "ALIKE"}, {"НО", "", "BUT"}, {"ИЛИ", "", "OR"}};

long CRusSemStructure::GetSimpleConj(long NodeNo, const CConj* Conj, long ConjCount) const
{
    if (NodeNo == -1)
        return -1;
    if (!m_Nodes[NodeNo].IsPrimitive())
        return -1;

    size_t i = 0;
    for (; i < ConjCount; i++)
        if (m_Nodes[NodeNo].m_Words[0].m_Lemma == Conj[i].conj)
            break;
    if (i == ConjCount)
        return -1;
    return i;
};

bool CRusSemStructure::IsCoordConj(long NodeNo) const
{
    return ((m_Nodes[NodeNo].GetType() == OborRoss) &&
            m_pData->Oborottos[m_Nodes[NodeNo].GetUnitNo()].m_bRusCoordConj) ||
           (m_Nodes[NodeNo].IsPrimitive() && (m_Nodes[NodeNo].m_Words[0].m_Lemma == "ПОТОМ")) ||
           (m_Nodes[NodeNo].IsPrimitive() && m_Nodes[NodeNo].HasPOS(CONJ) &&
            (GetSimpleConj(NodeNo, SimpleCoordConj, (sizeof(SimpleCoordConj) / sizeof(CConj))) != -1));
};

const CDictUnitInterp* CRusSemStructure::GetSubordConjFromTheBegining(long ClauseNo) const
{
    long NodeNo = FindFirstNode(ClauseNo);
    if (NodeNo == -1)
        return 0;
    const CDictUnitInterp* Conj = m_Nodes[NodeNo].GetInterp();

    // Обслуживаем случай типа "Папа хотя подсказывал мне, не смог мне помочь"
    // Некоторые союзы могут стоять сразу после субъекта
    if ((Conj == 0) || (Conj->m_DictType != OborRoss) || !m_pData->Oborottos[Conj->m_UnitNo].m_bRusSubConj ||
        (NodeNo == m_Nodes.size() - 1))
    {
        std::vector<long> Rels;
        GetIncomingInClauseRelations(NodeNo, Rels);
        if ((Rels.size() != 1) || !IsRusSubj(Rels[0]))
            return 0;
        const CDictUnitInterp* Conj = m_Nodes[NodeNo + 1].GetInterp();

        if ((Conj != 0) && (Conj->m_DictType == OborRoss) && m_pData->Oborottos[Conj->m_UnitNo].m_bRusSubConj &&
            m_pData->Oborottos[Conj->m_UnitNo].m_bRusSubConjCanBeAfterSubject)
            return Conj;
        else
            return 0;
    };

    return Conj;
};

long CRusSemStructure::GetCoordSimpleConj(long m_ClauseNo) const
{
    return GetSimpleConj(FindFirstNode(m_ClauseNo), SimpleCoordConj, (sizeof(SimpleCoordConj) / sizeof(CConj)));
};

// ========= союз        ====
//Когда ты пришел, я спал.
//Я просил, где он мог.

// == определительные придаточные (локативные и временные)
// Дом, где я живу, сгорел
// Лето, когда цветут помидоры, пройдет.

// ==== союзные слова с соотносительными местоимениями
//Я спал тогда, когда  ты пришел.
//Я пошел туда, куда ты пойдешь.
//Я знаю то, что ты знаешь.
//Я жил там, где ты жил.
//Я это сделал затем, чтобы ты услышал
//я вовлекаю тебя в то, что я люблю
//я думал о том, почему ты мне надоел

// ====== союзные слова с валентностью  GFi = ПРИД_ПР
// вопрос, где жить, мы снимем.
// проблема, куда идти

bool CRusSemStructure::IsConjWord(long NodeNo) const
{
    return HasGramFetAfterColon(NodeNo, "ВОПР");
};

long CRusSemStructure::GetConjWordFromClause(long ClauseNo) const
{
    for (long j = m_Clauses[ClauseNo].m_BeginNodeNo;
         (j < m_Clauses[ClauseNo].m_EndNodeNo) && ((j - m_Clauses[ClauseNo].m_BeginNodeNo) < ConjWordDistance); j++)
        if ((m_Nodes[j].GetInterp() != 0) && m_Nodes[j].IsPrimitive() && m_Nodes[j].m_bConjWord)
            return j;

    return -1;
};

bool CRusSemStructure::TryClauseConjWord(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    long ConjNodeNo = GetConjWordFromClause(ClauseNo2);
    if (ConjNodeNo == -1)
        return false;
    CDictUnitInterp Conj = *m_Nodes[ConjNodeNo].GetInterp();

    // в оборотах лежат только союзы
    if (Conj.m_DictType == OborRoss)
        return false;

    CValency V = GetSemRelOfPrepOrConj(Conj);
    typedef std::pair<int, std::string> PosLemmaPair;

    std::vector<PosLemmaPair> Relats;
    for (const auto& lexFunctField : m_Nodes[ConjNodeNo].m_LexFunctFields)
        if (lexFunctField.m_LexFunct == "Relat")
        {
            std::string Lemma = lexFunctField.m_Lemma;
            int i = Lemma.find("(");
            part_of_speech_mask_t Poses = 0;
            if (i != string::npos)
            {
                std::string q = Lemma.substr(i + 1, Lemma.find(")") - i - 1);
                Lemma.erase(i);
                Trim(Lemma);
                grammems_mask_t dummy;
                m_pData->GetCustomGrammems(q, dummy, Poses);
            };

            Relats.push_back(PosLemmaPair(Poses, Lemma));
        };

    // ищем простой  антецедент, например: для 'куда' ищем 'туда'
    // я жил там,  где ты жил.
    long MinDistance = 1000;
    long NodeNo = -1;

    for (long i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo1) && m_Nodes[i].IsWordContainer() && (m_Nodes[i].m_MainWordNo != -1))
        {
            long j = 0;
            for (; j < Relats.size(); j++)
                if ((m_Nodes[i].m_Words[m_Nodes[i].m_MainWordNo].m_Lemma == Relats[j].second) &&
                    ((Relats[j].first == 0) || (m_Nodes[i].m_Words[m_Nodes[i].m_MainWordNo].m_Poses & Relats[j].first)))
                    break;

            if (j == Relats.size())
                continue;

            long Distance = m_Nodes[ConjNodeNo].GetMinWordNo() - m_Nodes[i].GetMinWordNo();

            if ((Distance > 0) && (Distance < MinDistance))
            {
                MinDistance = Distance;
                NodeNo = i;
            };
        };

    if (NodeNo != -1)
        if (GetIncomingRelationsCount(ConjNodeNo) == 1)
        {

            AddRelation(CRusSemRelation(CValency("THESAME", A_C, GetRossHolder(Ross)), ConjNodeNo, NodeNo, ""));
            m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

            m_LexFuncts.push_back(CLexFunctRel(ConjNodeNo, NodeNo, "Relat"));
            return true;
            //};
        };

    CSemPattern P;
    CSynRealization SynReal;

    // для союза "что" есть  отдельное правило:TryClauseAnaphoricSubordWithoutAntecedent
    if (m_Nodes[ConjNodeNo].m_Words[0].m_Lemma == "ЧТО")
        return false;

    // вопрос, где жить, мы снимем.
    for (long i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo1) && (GetFreeActantPattern(i, P, SynReal, "ПРИД_ПР", true, "", true) ||
                                         GetFreeActantPattern(i, P, SynReal, "ПРИД_ПР_без_что", true, "", true))

        )
        {
            long Distance = m_Nodes[ConjNodeNo].GetMinWordNo() - m_Nodes[i].GetMinWordNo();
            if ((Distance > 0) && (Distance < MinDistance))
            {
                MinDistance = Distance;
                NodeNo = i;
            };
        };
    if (NodeNo != -1)
    {
        if (!GetFreeActantPattern(NodeNo, P, SynReal, "ПРИД_ПР", true, "", true))
            GetFreeActantPattern(NodeNo, P, SynReal, "ПРИД_ПР_без_что", true, "", true);

        // keep the dictionary of the cortege of the pattern ("нет ничего удивительного, что" is from Collocs)
        if (!P.m_PatternValency.m_RossHolder)
            P.m_PatternValency.m_RossHolder = GetRossHolder(Ross);
        AddRelation(CRusSemRelation(P.m_PatternValency, NodeNo, ConjNodeNo, ""));
        m_Relations.back().m_SynReal = SynReal;
        m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

        /*
		у главного слово ищем валентность, которую заполнила группа "о том", если
		находим тогда удаляем ее, например
		"я думал о том, почему ты мне надоел"
		*/
        uint16_t O_UnitNo = GetRoss(OborRoss)->LocateUnit("о+П", 1);
        std::vector<long> Nodes;
        GetOutcomingNodes(NodeNo, Nodes, false);
        for (const auto& node : Nodes)
            if (m_Nodes[node].IsLemma("ТОТ") && m_Nodes[node].HasThePrep(O_UnitNo))
                m_Nodes[node].m_bToDelete = true;

        return true;
    };

    // Мы выпили в день, когда ты уехал.
    // Я пошел в лес, где ты спал
    if (IsLocSemRel(V.m_RelationStr) || (V.m_RelationStr == "TIME"))
    {
        long NodeNo =
            IsLocSemRel(V.m_RelationStr) ? FindLocHost(ConjNodeNo, ClauseNo1) : FindTimeHost(ConjNodeNo, ClauseNo1);

        if (NodeNo != -1)
        {
            V.m_RossHolder = GetRossHolder(Ross);
            AddRelation(CRusSemRelation(V, NodeNo, ConjNodeNo, ""));
            m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

            return true;
        };
        if (IsLocSemRel(V.m_RelationStr))
            return false;
    };

    return false;
}

// я хотел,  чтобы ты ушел.
// он такой хороший, что я млею"
// он слишком хороший, чтобы выжить

bool CRusSemStructure::TryClauseCHTOBY_GG(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    long ConjNodeNo = FindFirstNode(ClauseNo2);
    if (ConjNodeNo == -1)
        return false;

    const CDictUnitInterp* Conj = m_Nodes[ConjNodeNo].GetInterp();
    if (Conj == 0)
        Conj = &EmptyInterp;
    std::string ConjStr = m_Nodes[ConjNodeNo].m_Words[0].GetWord();

    // если союз заполнил валентность в прид.пред, то это не союз, а союзное слово
    if (ConjStr == "ЧТО")
        if (GetIncomingRelationsCount(ConjNodeNo) > 0)
            return false;

    // союз 'что' должен лежать в обооротах
    if (ConjStr == "ЧТО")
        if (m_Nodes[ConjNodeNo].GetType() != OborRoss)
            return false;

    if ((ConjStr == "ЧТОБЫ") || (ConjStr == "ЧТО")
        //  появилась женщина , такая красивая , что они остановились
    )
    // ищем незаполненную валентность, которая выражается чтобы+ГГ_прш
    {
        std::vector<long> Nodes2;
        GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
        if (Nodes2.size() != 2)
            return false;
        long RootNodeNo2 = Nodes2.back();

        MakeLower(ConjStr);
        std::string SynFet1 = std::string(ConjStr) + std::string("+ГГ");
        std::string SynFet2 = std::string(ConjStr) + std::string("+инф");
        std::string SynFet3 = std::string(ConjStr) + std::string("+ГГ_прш");
        long MinDistance = 1000;
        long NodeNo = -1;
        CValency V;

        CSemPattern P;
        CSynRealization SynReal;
        CSynRealization BestSynReal;

        for (long i = 0; i < m_Nodes.size(); i++)
            if ((m_Nodes[i].m_Words.size() > 0) && IsInClause(i, ClauseNo1) && m_Nodes[i].IsWordContainer() &&
                ((GetFreeActantPattern(i, P, SynReal, "", false, SynFet1, true) &&
                  !HasRichPOS(Nodes2[1], INFINITIVE)) ||
                 (GetFreeActantPattern(i, P, SynReal, "", false, SynFet2, true) && HasRichPOS(Nodes2[1], INFINITIVE)) ||
                 (GetFreeActantPattern(i, P, SynReal, "", false, SynFet3, true) &&
                  m_Nodes[RootNodeNo2].HasOneGrammem(rPastTense))))
            {
                long Distance = m_Nodes[ConjNodeNo].GetMinWordNo() - m_Nodes[i].GetMinWordNo();
                if ((Distance > 0) && (Distance < MinDistance))
                {
                    BestSynReal = SynReal;
                    MinDistance = Distance;
                    NodeNo = i;
                    V = P.m_PatternValency;
                };
            };

        if (NodeNo != -1)
        {
            // keep the dictionary of the cortege of the pattern ("нет ничего удивительного, что" is from Collocs)
            if (!V.m_RossHolder)
                V.m_RossHolder = GetRossHolder(Ross);
            if (!CreateClauseRelation(ClauseRuleNo, ClauseNo1, ClauseNo2, V, ConjNodeNo, *Conj, NodeNo))
                return false;
            BestSynReal.m_Conj = *Conj;
            m_Relations.back().m_SynReal = BestSynReal;
            m_Relations.back().m_SyntacticRelation = "ПРИД_ПР";

            return true;
        };
    };
    return false;
};

// клауза с вершиной, выраженной императивом, не может быть
// связана с клаузой, вершина которой выражена глаголом в личной форме.

long CRusSemStructure::GetClauseCoordSimpleConj(long ClauseNo) const
{
    long ConjNodeNo = FindFirstNode(ClauseNo);
    if (ConjNodeNo == -1)
        return -1;
    const CDictUnitInterp* Conj = m_Nodes[ConjNodeNo].GetInterp();
    if (Conj == 0)
        return -1;
    if (Conj->m_DictType != OborRoss)
        return -1;
    if (!m_pData->Oborottos[Conj->m_UnitNo].m_bRusCoordConj)
        return -1;
    return ConjNodeNo;
};

// выдает граммемы числа и лица по сказуемому и подлежащему (если последнее есть)
uint64_t CRusSemStructure::GetPersonAndNumberGrammemsOfPredicate(long NodeNo)
{
    long Subj = GetRusSubj(NodeNo);
    uint64_t Grammems = m_Nodes[NodeNo].GetGrammems() & rAllNumbers;
    /*
	 берем лицо от подлежащего, если подлежащее есть
	*/
    if (Subj == -1)
        if (m_Nodes[NodeNo].HasOneGrammem(rPastTense))
            Grammems |= rAllPersons;
        else
            Grammems |= (m_Nodes[NodeNo].GetGrammems() & rAllPersons);
    else if (m_Nodes[Subj].HasGrammems(rAllPersons))
        Grammems |= (m_Nodes[Subj].GetGrammems() & rAllPersons);
    else
        Grammems |= _QM(rThirdPerson);

    return Grammems;
};

// Иван пришел, и Мария пришла
bool CRusSemStructure::TryClauseCoordSimpleConj(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    // "мне об этом сказали, и хоть я не огорчился особо, все бросились меня утешать"
    // здесь обрабатывается связь между первой и второй клаузой
    std::vector<long> Nodes1;
    GetRootsWithoutDeletedOrSyntaxTop(*this, ClauseNo1, Nodes1);
    if (Nodes1.size() == 0)
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() < 2)
        return false;


    long ConjNodeNo = GetClauseCoordSimpleConj(ClauseNo2);
    if (ConjNodeNo == -1)
        return false;
    const CDictUnitInterp* Conj = m_Nodes[ConjNodeNo].GetInterp();
    CValency V = GetSemRelOfPrepOrConj(*Conj);

    long PredicNodeNo1 = Nodes1.back();
    long PredicNodeNo2 = Nodes2.back();

    // the left clause is subordinate ("ругнулся, добавив покрепче, потому что ушибся; но засиял"): the coordinated
    // clause goes to the nearest clause on the left that is not subordinate, not a participle or gerund clause (the
    // subordinate clauses are joined to their hosts later)
    auto IsDependentClause = [&](long Clause, long Root) {
        long FirstNode = FindFirstNode(Clause);
        return (FirstNode != -1 && (GetSubordConjFromTheBegining(Clause) != 0 || IsConjWord(FirstNode))) ||
               m_Nodes[Root].HasPOS(ADVERB_PARTICIPLE) || m_Nodes[Root].HasPOS(PARTICIPLE);
    };
    // not after a clause with a conjunctive word: the coordination usually goes on inside it ("регионов, где доминировали
    // отрасли, а экономика строилась")
    long FirstNode1 = FindFirstNode(ClauseNo1);
    // and only a clause with its own subject: without it the clause goes on the subordinate one ("что они остановились
    // и поглядели друг на друга")
    if (FirstNode1 != -1 && !IsConjWord(FirstNode1) && IsDependentClause(ClauseNo1, PredicNodeNo1) &&
        GetRusSubj(PredicNodeNo2) != -1 &&
        !m_Nodes[PredicNodeNo2].HasPOS(ADVERB_PARTICIPLE) &&
        !m_Nodes[PredicNodeNo2].HasPOS(PARTICIPLE))
    {
        for (long Clause = ClauseNo1 - 1; Clause >= 0; Clause--)
        {
            if (m_Clauses[Clause].m_BeginNodeNo >= m_Clauses[ClauseNo1].m_BeginNodeNo)
                continue;
            std::vector<long> Roots;
            GetRootsWithoutDeletedOrSyntaxTop(*this, Clause, Roots);
            if (Roots.empty())
                break;
            if (IsDependentClause(Clause, Roots.back()))
                continue;
            PredicNodeNo1 = Roots.back();
            break;
        }
    }

    if (m_Nodes[PredicNodeNo1].HasPOS(ADVERB_PARTICIPLE) != m_Nodes[PredicNodeNo2].HasPOS(ADVERB_PARTICIPLE))
        return false;
    if (m_Nodes[PredicNodeNo1].HasPOS(PARTICIPLE) != m_Nodes[PredicNodeNo2].HasPOS(PARTICIPLE))
        return false;
    /*
	 если в одной  из  клауз нет подлежащего, а оно там должно  быть, тогда нужно проверить
	 согласование между вершинами клауз
	*/

    if (!m_Nodes[PredicNodeNo2].HasPOS(ADVERB_PARTICIPLE) && !m_Nodes[PredicNodeNo2].HasPOS(PARTICIPLE))
    {
        long Subj1 = GetRusSubj(PredicNodeNo1);
        long Subj2 = GetRusSubj(PredicNodeNo2);
        if ((Subj1 == -1) || (Subj2 == -1))
        {
            uint64_t Grams = (GetPersonAndNumberGrammemsOfPredicate(PredicNodeNo1) &
                              GetPersonAndNumberGrammemsOfPredicate(PredicNodeNo2));

            if (((Grams & rAllPersons) == 0) || ((Grams & rAllNumbers) == 0))
                return false;
        };
    };

    AddRelation(CRusSemRelation(V, PredicNodeNo1, PredicNodeNo2, ""));
    m_Relations.back().m_SynReal.m_Conj = *Conj;
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
    m_Nodes[Nodes2[0]].m_bToDelete = true;
    return true;
}

// a valency of the node (free or filled) can be expressed by SynFet ("что+ГГ")
bool CRusSemStructure::HasActantWithSynFet(long NodeNo, std::string SynFet)
{
    for (BYTE ValencyNo = 0; ValencyNo < m_Nodes[NodeNo].m_Vals.size(); ValencyNo++)
    {
        CSemPattern P;
        GetActantPattern(NodeNo, ValencyNo, P);
        for (long CortegeNo = 0; CortegeNo < P.GetGramCorteges().size(); CortegeNo++)
            if (P.GetSynFetStr(CortegeNo) == SynFet)
                return true;
    }
    return false;
};

bool CRusSemStructure::GetFreeActantPattern(long NodeNo, CSemPattern& P, CSynRealization& SynReal, std::string SynRel,
                                            bool CheckSynRel, std::string SynFet, bool CheckSynFet)
{

    SynReal.SetEmpty();
    std::vector<CValency> ValencyMisses;

    GetValencyMisses(NodeNo, ValencyMisses);

    for (BYTE ValencyNo = 0; ValencyNo < m_Nodes[NodeNo].m_Vals.size(); ValencyNo++)
    {
        GetActantPattern(NodeNo, ValencyNo, P);

        if (_find(ValencyMisses, P.m_PatternValency))
        {

            long CortegeNo = 0;
            for (; CortegeNo < P.GetGramCorteges().size(); CortegeNo++)
                if (CheckSynRel && !CheckSynFet && (P.GetSynRelStr(CortegeNo) == SynRel))
                    break;
                else if (CheckSynFet && !CheckSynRel && (P.GetSynFetStr(CortegeNo) == SynFet))
                    break;
                else if (CheckSynFet && CheckSynRel && (P.GetSynFetStr(CortegeNo) == SynFet) &&
                         (P.GetSynRelStr(CortegeNo) == SynRel))
                    break;

            if (CortegeNo < P.GetGramCorteges().size())
            {
                SynReal.m_Cortege = P.GetGramCorteges()[CortegeNo];
                SynReal.m_CortegeNo = CortegeNo;
                return true;
            };
        };
    };
    return false;
};

bool CRusSemStructure::TryClauseAnaphoricSubordWithoutAntecedent(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    // я сделал, что ты просил
    // ты понял, что так поступать нельзя

    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    if (Nodes1.size() != 1)
        return false;

    long AnaphoricNodeNo = FindFirstNode(ClauseNo2);
    if (AnaphoricNodeNo == -1)
        return false;
    if (!m_Nodes[AnaphoricNodeNo].IsPrimitive())
        return false;
    if ((m_Nodes[AnaphoricNodeNo].m_Words[0].m_Lemma != "КТО") &&
        (m_Nodes[AnaphoricNodeNo].m_Words[0].m_Lemma != "ЧТО") &&
        (m_Nodes[AnaphoricNodeNo].m_Words[0].m_Lemma != "КАК"))
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if ((Nodes2.size() != 1) && ((Nodes2.size() != 2) || (GetIncomingRelationsCount(AnaphoricNodeNo) > 0)))
        return false;

    long NodeNo = Nodes1[0];
    while (NodeNo != -1)
    {
        CSemPattern P;
        CSynRealization SynReal;

        if ((Nodes2.size() == 1) // союзное слово (является членом предложения в подч. клаузе)
            // союзное слово - только то, у которого в РОССе GF = *:ВОПР
            // (наречие "что" = "почему" (GF = НАР:ОБСТ_ГР) косвенный вопрос не вводит)
            && IsConjWord(AnaphoricNodeNo) &&
            (!GetFreeActantPattern(NodeNo, P, SynReal, "ПРИД_ПР_без_что", true, "", false)) &&
            // a direct object "что" ("я сделал, что ты просил") only for a word without a clause with the conjunction
            // "что" (что+ГГ): "обещал, что не оставит проблему" is the conjunction; an indirect question is the bare
            // ПРИД_ПР ("знаю, что случилось"); SynTagRus train: "считать, что" 257 SCONJ / 1 PRON, "знать" 152 / 49
            ((GetFreeActantPattern(NodeNo, P, SynReal, "п_доп", true, "", false) &&
              !HasActantWithSynFet(NodeNo, "что+ГГ")) ||
             GetFreeActantPattern(NodeNo, P, SynReal, "ПРИД_ПР", true, "", true))
            /* GF  = п_доп:В
			   GF  = ПРИД_ПР
			   GF  != ПРИД_ПР_без_что
			*/

        )
        {
            // я сделал, что ты просил
            // я знаю, чем он пилил
            // keep the dictionary of the cortege of the pattern ("нет ничего удивительного, что" is from Collocs)
            if (!P.m_PatternValency.m_RossHolder)
                P.m_PatternValency.m_RossHolder = GetRossHolder(Ross);
            AddRelation(CRusSemRelation(P.m_PatternValency, NodeNo, AnaphoricNodeNo, ""));
            m_Relations.back().m_SynReal = SynReal;
            m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

            return true;
        }
        else // союз
            if ((m_Nodes[AnaphoricNodeNo].GetType() == OborRoss) && m_Nodes[AnaphoricNodeNo].IsPrimitive() &&
                (m_Nodes[AnaphoricNodeNo].m_Words[0].m_Lemma == "ЧТО"))
                if (GetFreeActantPattern(NodeNo, P, SynReal, "", false, "что+ГГ", true) && (Nodes2.size() == 2) &&
                    !HasRichPOS(Nodes2[1],
                                INFINITIVE) // "я знаю, что делать", инфинитив не может подчиняться союзу "что"
                )
                {
                    // я знаю, что ты ушел
                    // я считал, что он ушел
                    m_Nodes[AnaphoricNodeNo].m_bToDelete = true;
                    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
                    assert(Nodes2.size() == 1);
                    // keep the dictionary of the cortege of the pattern ("нет ничего удивительного, что" is from Collocs)
                    if (!P.m_PatternValency.m_RossHolder)
                        P.m_PatternValency.m_RossHolder = GetRossHolder(Ross);
                    AddRelation(CRusSemRelation(P.m_PatternValency, NodeNo, Nodes2[0], ""));
                    m_Relations.back().m_SynReal = SynReal;
                    m_Relations.back().m_SynReal.m_Conj = *m_Nodes[AnaphoricNodeNo].GetInterp();
                    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

                    return true;
                };

        long Value = 0;
        long BestNodeNo = -1;
        for (long i = 0; i < m_Nodes.size(); i++)
            if (IsInClause(i, ClauseNo1) && (m_Nodes[i].IsWordContainer()) && m_Nodes[NodeNo].IsWordContainer() &&
                (m_Nodes[NodeNo].GetMinWordNo() < m_Nodes[i].GetMinWordNo()) && (FindFirstRelation(NodeNo, i) != -1) &&
                (Value < (m_Nodes[i].GetMinWordNo() - m_Nodes[NodeNo].GetMinWordNo())))
            {
                Value = m_Nodes[i].GetMinWordNo() - m_Nodes[NodeNo].GetMinWordNo();
                BestNodeNo = i;
            };

        NodeNo = BestNodeNo;
    };

    if ((Nodes2.size() == 1) // союзное слово (является членом предложения в подч. клаузе)
        && (m_Nodes[AnaphoricNodeNo].GetType() != OborRoss) && m_Nodes[AnaphoricNodeNo].IsPrimitive() &&
        (m_Nodes[AnaphoricNodeNo].m_Words[0].m_Lemma == "ЧТО") && IsConjWord(AnaphoricNodeNo))
    {

        /*
		  Эта значение союзного слова "что" используется довольно редко,
		  например, во фразах
		  "он вернулся, что оказалось неожиданностью" или
		  "клиенты разбросаны по большой территории , что затрудняет эффективное расширение сети"
		   поэтому считаем, что это отношение факультативно,
		   в надежде, что какой-нибудь другой варинт сработает
	   */

        // not after a word with a clause with the conjunction "что" in its article (free or not: "обещало сто сорок
        // раз, что ..."): "докладывает, что много приезжает" is the conjunction
        if (HasActantWithSynFet(Nodes1[0], "что+ГГ"))
            return false;
        // "что" refers to the clause before it, not after ("сколько приезжает - столько и уезжает")
        if (m_Clauses[ClauseNo1].m_BeginNodeNo > m_Clauses[ClauseNo2].m_BeginNodeNo)
            return false;
        CValency V("CONTEN", A_C);
        V.m_RossHolder = GetRossHolder(Ross);
        V.m_bOptional = true;
        AddRelation(CRusSemRelation(V, Nodes1[0], AnaphoricNodeNo, ""));
        m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
        return true;
    }

    return false;
};

/*
1)  проверить, что первой валентности приписаны только SF1 = ANIM или SF1 = ORG, если нет, то выйти из процедуры;2)  проверить, есть ли согласование между подлежащим первой клаузы,  если оно есть;
3)  оторвать связь ПОДЛ между "что" и вершиной клаузы;
4)  взять анафорическое местоимение из предыдущей клаузы или восстановить его по существительному:
мальчик знал, что будет скучать по ней => мальчик знал, что он будет скучать по ней
девочка знала, что будет скучать по ней => девочка знала, что она будет скучать по ней
общество знало, что будет скучать по ней => общество знало, что оно будет скучать по ней
5) поставить новое местоимение на место подлежащего
8) провести стрелку ПОДЛ от вершины второй клаузы к анаф. мест;
9) провести стрелку THESAME от анаф. мест к подлежащему второй клаузы;
*/

CRusSemNode CRusSemStructure::CreatePronounByLemma(std::string Lemma)
{
    const CLemmatizer* P = m_pData->GetRusLemmatizer();
    std::vector<CFormInfo> ParadigmCollection;
    P->CreateParadigmCollection(true, Lemma, false, false, ParadigmCollection);
    assert(!ParadigmCollection.empty());
    std::string GramCodes = ParadigmCollection[0].GetSrcAncode();
    grammems_mask_t Grammems = m_pData->GetRusGramTab()->GetAllGrammems(GramCodes.c_str());

    CRusSemWord SemWord(-1, Lemma);
    SemWord.SetFormGrammems(Grammems);
    SemWord.m_Poses = 1 << PRONOUN;
    SemWord.SetWord(Lemma);
    SemWord.m_CharCase = LowLow;
    SemWord.m_ParadigmId = ParadigmCollection[0].GetParadigmId();
    SemWord.m_IsPunct = false;
    SemWord.m_pData = m_pData;
    CRusSemNode N;
    N.m_Words.push_back(SemWord);
    N.SetGrammems(SemWord.GetAllGrammems());
    N.m_GramCodes = GramCodes;
    N.m_SynGroupTypeStr = "";
    N.SetMainWordNo(0);
    MakeLower(Lemma);
    CDictUnitInterp I;
    I.m_UnitNo = GetRossHolder(Ross)->LocateUnit(Lemma.c_str(), 1);
    I.m_DictType = Ross;
    assert(I.m_UnitNo != ErrUnitNo);
    N.AddInterp(I);
    return N;
};

CRusSemNode CRusSemStructure::CreateAnaphoricPronoun(long PrototypeNode)
{
    if (HasRichPOS(m_Nodes[PrototypeNode], PRONOUN))
        return m_Nodes[PrototypeNode];

    std::string Lemma;
    if (m_Nodes[PrototypeNode].HasOneGrammem(rPlural))
        Lemma = "ОНИ";
    else if (m_Nodes[PrototypeNode].HasOneGrammem(rNeutrum))
        Lemma = "ОНО";
    else if (m_Nodes[PrototypeNode].HasOneGrammem(rMasculinum))
        Lemma = "ОН";
    else if (m_Nodes[PrototypeNode].HasOneGrammem(rFeminum))
        Lemma = "ОНА";
    else if (m_Nodes[PrototypeNode].m_NodeType == MNA)
        Lemma = "ОНИ";
    else
        Lemma = "ОН";

    CRusSemNode N = CreatePronounByLemma(Lemma);
    N.m_NodeSemFets = m_Nodes[PrototypeNode].m_NodeSemFets;
    N.m_SemCategory = m_Nodes[PrototypeNode].m_SemCategory;
    return N;
};

bool CRusSemStructure::TryClauseCHTO_WITH_ANIMAT(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    return false;
    //0)
    long ConjNodeNo = FindFirstNode(ClauseNo2);
    if ((ConjNodeNo == -1) || !m_Nodes[ConjNodeNo].IsPrimitive())
        return false;

    CDictUnitInterp* Conj = m_Nodes[ConjNodeNo].GetInterp();
    std::string ConjStr = m_Nodes[ConjNodeNo].m_Words[0].GetWord();

    if (ConjStr != "ЧТО")
        return false;
    if (Conj == 0)
        return false;
    if (Conj->m_DictType != Ross)
        return false;

    // если это союз, то выходим из этого правила
    CRelSet R = GetIncomingRelations(ConjNodeNo, false);
    if (R.m_RelsCount == 0)
        return false;
    if (m_Relations[R.m_Rels[0]].m_SyntacticRelation != "подл")
        return false;
    long Root2 = m_Relations[R.m_Rels[0]].m_SourceNodeNo;
    // 1)  проверить, что первой валентности приписаны только SF1 = ANIM или разновидности ANIM
    // например, ORG, если нет, то выйти из процедуры;
    if (m_Nodes[Root2].GetType() == NoneRoss)
        return false;

    if (!SemFetActantIsEqualOrLower(GetRossHolder(m_Nodes[Root2].GetType()), m_Nodes[Root2].GetUnitNo(), 1, 0, "ANIM",
                                    &m_pData->m_HierarchySemFetDoc))
        return false;

    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    if (Nodes1.size() != 1)
        return false;
    long PrototypeSubj = GetRusSubj(Nodes1[0]);
    if (PrototypeSubj == -1)
        return false;
    //2)  проверить, есть ли согласование между подлежащим первой клаузы,  если оно есть;
    if (!CheckSubjectPredicateRelation(PrototypeSubj, Root2))
        return false;

    CRusSemNode NewSubj = CreateAnaphoricPronoun(PrototypeSubj);
    long WordNo = m_Nodes[ConjNodeNo].m_Words[0].m_WordNo + 1;
    FreeWordNo(WordNo);
    NewSubj.m_Words[0].m_WordNo = WordNo;
    NewSubj.m_ClauseNo = ClauseNo2;
    CRusSemRelation newRel = m_Relations[R.m_Rels[0]];
    EraseRelation(R.m_Rels[0], "CHTO_WITH_ANIMAT");
    newRel.m_TargetNodeNo = InsertNode(NewSubj);
    AddRelation(newRel);
    //всегда возвращаем false, поскольку другая процедура должна построить межклаузную связь на союзе
    // "что", который теперь уже союз, ведь он стоит изолированно
    Conj->m_DictType = OborRoss;
    Conj->m_UnitNo = GetRossHolder(OborRoss)->LocateUnit("что", 1);
    return false;
};

bool CRusSemStructure::TryClauseZeroSubordWithoutAntecedent(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    // я думаю,  ты ушел
    long NodeNo2 = FindFirstNode(ClauseNo2);
    if (NodeNo2 == -1)
        return false;
    // ищем ближайший слева узел
    long NodeNo1 = FindLeftClosestNode(NodeNo2);
    if (NodeNo1 == -1)
        return false;
    if (!IsInClause(NodeNo1, ClauseNo1))
        return false;
    // проверяем наличие незаполненной валентности  на 0+ГГ
    CSemPattern P;
    CSynRealization SynReal;
    if (!GetFreeActantPattern(NodeNo1, P, SynReal, "", false, "0+ГГ", true))
        return false;
    // keep the dictionary of the cortege of the pattern ("нет ничего удивительного, что" is from Collocs)
    if (!P.m_PatternValency.m_RossHolder)
        P.m_PatternValency.m_RossHolder = GetRossHolder(Ross);

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if ((Nodes2.size() != 1))
        return false;
    AddRelation(CRusSemRelation(P.m_PatternValency, NodeNo1, Nodes2[0], ""));
    m_Relations.back().m_SynReal = SynReal;
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    return true;
};

bool CRusSemStructure::TryClauseSimpleComma(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    if (m_ClauseConnectionType != AllPossibleClauseRules)
        return false;
    // я пришел,  ты ушел
    long NodeNo2 = FindFirstNode(ClauseNo2);
    if (NodeNo2 == -1)
        return false;

    // ищем последний  не абстрактный  узел клаузы 1
    long NodeNo1 = m_Clauses[ClauseNo1].m_EndNodeNo - 1;
    for (; (NodeNo1 >= m_Clauses[ClauseNo1].m_BeginNodeNo) && m_Nodes[NodeNo1].IsAbstract(); NodeNo1--)
    {
        // no body
    }

    if (NodeNo1 < m_Clauses[ClauseNo1].m_BeginNodeNo)
        return false;

    if (m_Nodes[NodeNo1].GetMinWordNo() > m_Nodes[NodeNo2].GetMinWordNo())
        return false;
    // a semicolon ("распинал начальника; все начальники стояли"), but a clause with a coordinating conjunction
    // is joined by the conjunction rule ("ругнулся, потому что ушибся; но засиял")
    bool bSemicolon = m_Nodes[NodeNo1].HasPostPunct(';');
    if (!m_Nodes[NodeNo1].HasPostPunct(',') && !bSemicolon)
        return false;
    if (bSemicolon && (GetClauseCoordSimpleConj(ClauseNo2) != -1))
        return false;

    // a subordinate clause is not joined by a comma ("Считается, что сфера ...")
    if ((GetSubordConjFromTheBegining(ClauseNo2) != 0) || IsConjWord(NodeNo2))
        return false;

    // a clause with several roots ("развивается телефонная и радиосвязь") is joined by its syntax top
    std::vector<long> Nodes1, Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    long Root1 = GetMainRoot(*this, ClauseNo1, Nodes1);
    long Root2 = GetMainRoot(*this, ClauseNo2, Nodes2);
    if ((Root1 == -1) || (Root2 == -1))
        return false;
    if ((Nodes1.size() != 1) && (Root1 != m_Clauses[ClauseNo1].m_ClauseSyntaxTop))
        return false;
    if ((Nodes2.size() != 1) && (Root2 != m_Clauses[ClauseNo2].m_ClauseSyntaxTop))
        return false;

    if (m_Nodes[Root1].HasPOS(ADVERB_PARTICIPLE) != m_Nodes[Root2].HasPOS(ADVERB_PARTICIPLE))
        return false;
    if (m_Nodes[Root1].HasPOS(PARTICIPLE) != m_Nodes[Root2].HasPOS(PARTICIPLE))
        return false;

    AddRelation(CRusSemRelation(CValency("AND", A_C), Root1, Root2, "примык"));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
    return true;
};

// a clause after a colon explains the last nominal word of the clause before it ("говорят вот что: китайцы не
// обживаются", "прикнопила обязательный плакат: увидишь немца - убей его") or this clause itself ("он сказал: я приду");
// the valency 0+ГГ of the left word is filled before by TryClauseZeroSubordWithoutAntecedent ("я думаю: ты ушел").
// SynTagRus train: the right clause depends on the left one in 95% of the sentences with one colon (parataxis), the
// last nominal word before the colon or else the top of the left clause is its host in 57%.
bool CRusSemStructure::TryClauseColon(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    if (ClauseNo1 + 1 != ClauseNo2)
        return false;
    long NodeNo2 = FindFirstNode(ClauseNo2);
    if (NodeNo2 == -1)
        return false;
    long NodeNo1 = m_Clauses[ClauseNo1].m_EndNodeNo - 1;
    for (; (NodeNo1 >= m_Clauses[ClauseNo1].m_BeginNodeNo) && m_Nodes[NodeNo1].IsAbstract(); NodeNo1--)
    {
        // no body
    }
    if (NodeNo1 < m_Clauses[ClauseNo1].m_BeginNodeNo)
        return false;
    if (!m_Nodes[NodeNo1].HasPostPunct(':'))
        return false;
    if ((GetSubordConjFromTheBegining(ClauseNo2) != 0) || IsConjWord(NodeNo2))
        return false;

    std::vector<long> Nodes1, Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    long Root1 = GetMainRoot(*this, ClauseNo1, Nodes1);
    long Root2 = GetMainRoot(*this, ClauseNo2, Nodes2);
    if ((Root1 == -1) || (Root2 == -1))
        return false;
    if ((Nodes2.size() != 1) && (Root2 != m_Clauses[ClauseNo2].m_ClauseSyntaxTop))
        return false;

    bool bNominal = HasRichPOS(NodeNo1, NOUN) || HasRichPOS(NodeNo1, PRONOUN) || HasRichPOS(NodeNo1, PRONOUN_P) ||
                    HasRichPOS(NodeNo1, NUMERAL) || HasRichPOS(NodeNo1, ADJ_FULL) || m_Nodes[NodeNo1].m_NodeType == MNA;
    if (bNominal && (NodeNo1 != Root1))
    {
        AddRelation(CRusSemRelation(CValency("IDENT", A_C), NodeNo1, Root2, "примык"));
    }
    else
    {
        if ((Nodes1.size() != 1) && (Root1 != m_Clauses[ClauseNo1].m_ClauseSyntaxTop))
            return false;
        AddRelation(CRusSemRelation(CValency("TOGETHER", A_C), Root1, Root2, "примык"));
    }
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
    return true;
};

bool CRusSemStructure::TryBracketClause(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    // я пришел (ты ушел)
    if (ClauseNo1 + 1 != ClauseNo2)
        return false;
    if (!m_Clauses[ClauseNo2].m_bBracketed)
        return false;

    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    if ((Nodes1.size() != 1))
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if ((Nodes2.size() != 1))
        return false;

    // a noun phrase in brackets after a noun names it or its parts: "своего технического состава (АТС, кабельные
    // и телефонные линии связи и другое)"
    long First2 = -1;
    for (long i = m_Clauses[ClauseNo2].m_BeginNodeNo; i < m_Clauses[ClauseNo2].m_EndNodeNo && First2 == -1; i++)
        if (m_Nodes[i].IsWordContainer() && !(m_Nodes[i].IsPrimitive() && m_Nodes[i].m_Words[0].GetWord() == "("))
            First2 = i;
    if (First2 != -1 && HasRichPOS(First2, NOUN) && (HasRichPOS(Nodes2[0], NOUN) || m_Nodes[Nodes2[0]].m_NodeType == MNA))
    {
        long Prev = FindLeftClosestNode(First2);
        if (Prev != -1 && m_Nodes[Prev].m_ClauseNo == ClauseNo1 && HasRichPOS(Prev, NOUN) &&
            CanHaveRightClauseRelation(Prev, Nodes2[0]))
        {
            AddRelation(CRusSemRelation(CValency("IDENT", A_C), Prev, Nodes2[0], ""));
            m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
            return true;
        }
    }

    AddRelation(CRusSemRelation(CValency("TOGETHER", A_C), Nodes1[0], Nodes2[0], "примык"));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
    return true;
};

// если ты живешь, то я живу
// чем лучше он видел, тем хуже он шел
// когда он пришел, то я уже спал (устар)
// что касается меня, то я уехал
bool CRusSemStructure::TryClauseSubordDoubleConj(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{

    std::vector<long> ConjNodes;
    size_t i = 0;
    for (; i < m_pData->m_DisruptConj.size(); i++)
    {
        const CDoubleConj& C = m_pData->m_DisruptConj[i];
        ConjNodes.clear();
        long ItemNo = 0;
        for (long NodeNo = m_Clauses[ClauseNo1].m_BeginNodeNo; NodeNo < m_Clauses[ClauseNo1].m_EndNodeNo; NodeNo++)
        {
            if (!m_Nodes[NodeNo].IsPrimitive())
                break;
            if (ItemNo == C.m_FirstPart.size())
                break;
            std::string Word = m_Nodes[NodeNo].m_Words[0].GetWord();
            if (Word != C.m_FirstPart[ItemNo])
                break;
            ConjNodes.push_back(NodeNo);
            ItemNo++;
        }
        if (ItemNo != C.m_FirstPart.size())
            continue;
        ItemNo = 0;
        for (long NodeNo = m_Clauses[ClauseNo2].m_BeginNodeNo; NodeNo < m_Clauses[ClauseNo2].m_EndNodeNo; NodeNo++)
        {
            if (!m_Nodes[NodeNo].IsPrimitive())
                break;
            if (ItemNo == C.m_SecondPart.size())
                break;
            if (m_Nodes[NodeNo].m_Words[0].m_Lemma != C.m_SecondPart[ItemNo])
                break;
            ConjNodes.push_back(NodeNo);
            ItemNo++;
        }
        if (ItemNo != C.m_SecondPart.size())
            continue;
        break;
    };
    if (i == m_pData->m_DisruptConj.size())
        return false;
    long UnitNo = m_pData->m_DisruptConj[i].m_UnitNo;
    CDictUnitInterp Conj = CDictUnitInterp(OborRoss, UnitNo);
    CValency V = GetSemRelOfPrepOrConj(Conj);
    for (i = 0; i < ConjNodes.size(); i++)
        m_Nodes[ConjNodes[i]].m_bToDelete = true;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 1)
        return false;

    CSemPattern P;
    P.InitSemPattern(GetRossHolder(OborRoss), UnitNo, 2, 0);
    if (!P.LoadGramFromDict())
        return false;

    long l = 0;
    for (; l < P.GetGramCorteges().size(); l++)
    {
        std::string SynRel = P.GetSynRelStr(l);
        if ((SynRel == "инф") && IsInfinitiveOrMNAInfinitive(Nodes2[0]))
            break;
        if ((SynRel == "ГГ_прш") && m_Nodes[Nodes2[0]].HasOneGrammem(rPastTense))
            break;
        if ((SynRel == "ПРОП_личн") && (!HasRichPOS(Nodes2[0], INFINITIVE)))
            break;

        if ((SynRel == "ПРОП") || (SynRel == "ГГ"))
            break;
    };

    if (l == P.GetGramCorteges().size())
        return false;

    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    if (Nodes1.size() != 1)
        return false;

    AddRelation(CRusSemRelation(V, Nodes2[0], Nodes1[0], ""));
    m_Relations.back().m_SynReal.m_Conj = Conj;
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    m_LexFuncts.push_back(CLexFunctRel(m_Relations.back().m_SourceNodeNo,
                                       m_Relations.back().m_TargetNodeNo, "DoubleConj"));

    return true;
}

// я живу, улыбаясь
bool CRusSemStructure::TryClauseDeeprichastie(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    std::vector<long> Nodes1;
    GetRootsWithoutDeletedOrSyntaxTop(*this, ClauseNo1, Nodes1);
    for (size_t i = 0; i < Nodes1.size(); i++)
        if (HasRichPOS(Nodes1[i], CONJ) || HasRichPOS(Nodes1[i], ADV))
        {
            Nodes1.erase(Nodes1.begin() + i);
            i--;
        }

    if (Nodes1.size() != 1)
        return false;
    if (HasRichPOS(Nodes1[0], ADVERB_PARTICIPLE))
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);

    if (Nodes2.size() != 1)
        return false;
    if (!HasRichPOS(Nodes2[0], ADVERB_PARTICIPLE))
        return false;

    std::vector<long> Rels;

    /*
	может не быть подлежащего, например:
	"можно потроить город, не тратя денег."
	*/
    long SubjNodeNo = GetRusSubj(Nodes1[0]);
    if (SubjNodeNo != -1)
    {
        CValency V("F-ACT", A_C, 0);
        if (m_Nodes[Nodes2[0]].m_Vals.size() > 0)
            V = m_Nodes[Nodes2[0]].m_Vals[0];

        m_DopRelations.push_back(CRusSemRelation(V, Nodes2[0], SubjNodeNo, ""));
    };

    CValency V1("TOGETHER", A_C, 0);
    AddRelation(CRusSemRelation(V1, Nodes1[0], Nodes2[0], ""));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    return true;
};

/*
 идет по всем узлам, которые находятся между NodeNo1 и  NodeNo2, которой принадлежит клаузе NodeNo1.
 пусть Х - один такой узел. Если хотя бы одно отношение (входящее или выходящее) связывается
 с узлом, который находится за пределами  отрезка [m_Nodes[NodeNo1].GetMinWordNo(), m_Nodes[NodeNo2].GetMinWordNo()],
 то функция возвращает ложь. В противном случае - истина.
 Фактически, эта функция - проверка проективности будущего межклаузного отношения между узлом NodeNo
 и узлом NodeNo2.
*/
bool CRusSemStructure::CanHaveRightClauseRelation(long NodeNo1, long NodeNo2) const
{
    long LastClauseNode = m_Clauses[m_Nodes[NodeNo1].m_ClauseNo].m_EndNodeNo - 1;
    long BeginNodeNo = m_Clauses[m_Nodes[NodeNo1].m_ClauseNo].m_BeginNodeNo;
    for (; LastClauseNode >= BeginNodeNo; LastClauseNode--)
        if (m_Nodes[LastClauseNode].IsWordContainer())
            break;

    for (int i = NodeNo1 + 1; i < LastClauseNode + 1; i++)
        if (m_Nodes[i].IsWordContainer() && m_Nodes[NodeNo1].IsWordContainer() &&
            m_Nodes[LastClauseNode].IsWordContainer())
            if (m_Nodes[i].GetMinWordNo() < m_Nodes[NodeNo2].GetMinWordNo())
            {
                //  копул приравниваем его хозяину
                if (m_Nodes[i].m_NodeType == Copul)
                {
                    std::vector<long> Rels1;
                    GetIncomingInClauseRelations(i, Rels1);
                    if (Rels1.size() == 1)
                        if (!IsBetween(m_Nodes[m_Relations[Rels1[0]].m_SourceNodeNo], m_Nodes[NodeNo1],
                                       m_Nodes[NodeNo2]))
                            continue;
                };
                std::vector<long> Rels;
                GetRelations(i, Rels, false);

                for (const auto& rel : Rels)
                {
                    long nd = (m_Relations[rel].m_SourceNodeNo == i) ? m_Relations[rel].m_TargetNodeNo
                                                                         : m_Relations[rel].m_SourceNodeNo;
                    //  копул приравниваем его хозяину
                    if (m_Nodes[nd].m_NodeType == Copul)
                    {
                        std::vector<long> Rels1;
                        GetIncomingInClauseRelations(i, Rels1);
                        if (Rels1.size() == 1)
                            nd = m_Relations[Rels1[0]].m_SourceNodeNo;
                    };

                    if ((nd != NodeNo1) && !IsBetween(m_Nodes[nd], m_Nodes[NodeNo1], m_Nodes[NodeNo2]))
                        return false;
                };
            };
    return true;
};

// the case of a noun after a numeral is the case of the whole group ("Работают 15 фирм" - nominative), but
// a participle can agree with the form of the noun itself: "Работают 15 фирм, занимающихся сборкой"
bool CRusSemStructure::NumeralNounGleiche(long NounNodeNo, long AdjNodeNo) const
{
    const CRusSemNode& N = m_Nodes[NounNodeNo];
    if (N.m_MainWordNo == -1 || !HasOutcomingSynRelation(NounNodeNo, "ЧИСЛ_СУЩ"))
        return false;
    return m_pData->GetRusGramTab()->GleicheGenderNumberCase(N.m_TypeAncode.c_str(),
                                                             N.m_Words[N.m_MainWordNo].m_GramCodes.c_str(),
                                                             m_Nodes[AdjNodeNo].m_GramCodes.c_str()) > 0;
}

//Сгорел дом, стоявший на пригорке
bool CRusSemStructure::TryClausePrichastie(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);

    if (Nodes2.size() != 1)
        return false;
    if (!HasRichPOS(Nodes2[0], PARTICIPLE))
        return false;

    std::vector<long> Rels;
    GetOutcomingRelations(Nodes2[0], Rels, false);

    long i = 0;
    for (; i < m_Nodes[Nodes2[0]].m_Vals.size(); i++)
    {
        long k = 0;
        for (; k < Rels.size(); k++)
        {
            assert(i < m_Nodes[Nodes2[0]].m_ValsLayout.size());
            size_t debug = m_Nodes[Nodes2[0]].m_ValsLayout.size();
            debug = m_Nodes[Nodes2[0]].m_ValsLayout[i];
            debug = m_Nodes[Nodes2[0]].m_Vals.size();
            if (m_Relations[Rels[k]].m_Valency == m_Nodes[Nodes2[0]].m_Vals[m_Nodes[Nodes2[0]].m_ValsLayout[i]])
                break;
        }

        if (k == Rels.size())
            break;
    };
    if (i == m_Nodes[Nodes2[0]].m_Vals.size())
        return false;

    CValency V = m_Nodes[Nodes2[0]].m_Vals[m_Nodes[Nodes2[0]].m_ValsLayout[i]];

    long NounNodeNo = -1;
    if (m_Clauses[ClauseNo2].m_ClauseType == PARTICIPLE_T)
    {
        // an indeclinable noun agrees with any participle ("филиал компании "LEDA Systems", занимающийся"), it is
        // the host only if no declinable noun agrees
        long IndeclinableNodeNo = -1;
        for (long i = m_Clauses[ClauseNo1].m_EndNodeNo - 1; i >= m_Clauses[ClauseNo1].m_BeginNodeNo; i--)
            if (m_Nodes[i].IsWordContainer() && m_Nodes[Nodes2[0]].IsWordContainer())
                if (FullGleiche(i, Nodes2[0]) || NumeralNounGleiche(i, Nodes2[0]))
                    if ((m_Nodes[i].GetMinWordNo() < m_Nodes[Nodes2[0]].GetMinWordNo()) &&
                        CanHaveRightClauseRelation(i, Nodes2[0]))
                    {
                        if (IsIndeclinableNoun(i))
                        {
                            if (IndeclinableNodeNo == -1)
                                IndeclinableNodeNo = i;
                            continue;
                        }
                        NounNodeNo = i;
                        break;
                    };
        // only an indeclinable noun in brackets ("линии ТАЕ (ВОЛС ТАЕ), проходящей"): the host is before the brackets
        if (NounNodeNo == -1 && !m_Clauses[ClauseNo1].m_bBracketed)
            NounNodeNo = IndeclinableNodeNo;
    }
    else if (m_Clauses[ClauseNo2].m_ClauseType == UNDETACHED_ADJ_PATIC)
    {
        for (long i = m_Clauses[ClauseNo1].m_BeginNodeNo; i < m_Clauses[ClauseNo1].m_EndNodeNo; i++)
            if (m_Nodes[i].IsWordContainer() && m_Nodes[Nodes2[0]].IsWordContainer())
                if (FullGleiche(i, Nodes2[0]))
                    if (m_Nodes[i].GetMinWordNo() > m_Nodes[Nodes2[0]].GetMinWordNo())
                    {
                        NounNodeNo = i;
                        break;
                    };
    };

    if (NounNodeNo != -1)
    {
        /*
		 валентность причастия,которую заполняет сущесвительное,
		 относим в дополнительные отношения,  а не в основной граф.
		  Это нужно, чтобы на основных отношениях получалось дерево,
		  т.е. стрелка бы  шла от существительного к причастию.
		*/
        m_DopRelations.push_back(CRusSemRelation(V, Nodes2[0], NounNodeNo, ""));

        AddRelation(CRusSemRelation(CValency("PROPERT", A_C), NounNodeNo, Nodes2[0], ""));
        m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

        // если перед нами страдательное причастие
        if (m_Nodes[Nodes2[0]].HasOneGrammem(rPassiveVoice))
            // попробуем  построить LF типа "экзамен, проведенный вчера"
            // или "письмо, отправленное вчера"
            BuildVerbLexFunctParameterForTheNodes(NounNodeNo, Nodes2[0]);

        /*
		  если главное слово неизменяемо, а  причастие имеет только одно число,
		  тогда нужно спроецировать число на главное слово, поскольку
		  подлежащее с главным словом должно быть согласовано по числу
		  например: "пальто, сорванное мной"
		*/
        if (m_Nodes[NounNodeNo].HasGrammems(rAllNumbers))
            if ((m_Nodes[Nodes2[0]].GetGrammems() & rAllNumbers) == _QM(rSingular))
                m_Nodes[NounNodeNo].DeleteGrammems(_QM(rPlural));
            else if ((m_Nodes[Nodes2[0]].GetGrammems() & rAllNumbers) == _QM(rPlural))
                m_Nodes[NounNodeNo].DeleteGrammems(_QM(rSingular));

        return true;
    };

    return false;
};

long CRusSemStructure::GetKOTORYJorKAKOJ(long ClauseNo) const
{
    for (size_t i = 0; i < m_Nodes.size(); i++)
        if (IsInClause(i, ClauseNo))
            if (m_Nodes[i].IsPrimitive())
                if ((m_Nodes[i].m_Words[0].m_Lemma == "КОТОРЫЙ") || (m_Nodes[i].m_Words[0].m_Lemma == "КАКОЙ"))
                    return i;

    return -1;
};

//я  знаю человека,  которого ты видел
// Я узнал женщину, какой я никогда не видел.
bool CRusSemStructure::TryClauseKOTORYJ(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    long KOTORYJ_NodeNo = GetKOTORYJorKAKOJ(ClauseNo2);

    if (KOTORYJ_NodeNo == -1)
        return false;

    // an indeclinable noun is the antecedent only if no declinable noun agrees ("компании "ОТЕ", которая")
    long IndeclinableNodeNo = -1;
    long nd = FindLeftClosestNode(KOTORYJ_NodeNo);
    for (; nd != -1; nd = FindLeftClosestNode(nd))
        if (IsInClause(nd, ClauseNo1) && HasRichPOS(nd, NOUN) &&
            m_pData->GetRusGramTab()->GleicheGenderNumber(m_Nodes[nd].m_GramCodes.c_str(),
                                                          m_Nodes[KOTORYJ_NodeNo].m_GramCodes.c_str()))
        {
            if (!IsIndeclinableNoun(nd))
                break;
            if (IndeclinableNodeNo == -1)
                IndeclinableNodeNo = nd;
        }

    if (nd == -1)
        nd = IndeclinableNodeNo;
    if (nd == -1)
        return false;

    long HostNodeNo = nd;
    m_Nodes[nd].m_GramCodes = m_pData->GetRusGramTab()->GleicheAncode1(GenderNumber0, m_Nodes[nd].m_GramCodes.c_str(),
                                                                       m_Nodes[KOTORYJ_NodeNo].m_GramCodes.c_str());
    m_Nodes[nd].SetGrammems(m_pData->GetRusGramTab()->GetAllGrammems(m_Nodes[nd].m_GramCodes.c_str()) &
                            m_Nodes[nd].GetGrammems());
    AddRelation(CRusSemRelation(CValency("THESAME", A_C, GetRossHolder(Ross)), KOTORYJ_NodeNo, HostNodeNo, ""));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;
    // переносим одушевленность с узла HostNodeNo на узел KOTORYJ_NodeNo, если у HostNodeNo она определена
    if (m_Nodes[HostNodeNo].HasOneGrammem(rAnimative) && !m_Nodes[HostNodeNo].HasOneGrammem(rNonAnimative))
    {
        AddSemFet(m_Nodes[KOTORYJ_NodeNo], "ANIM");
    }

    return true;
}

// Будь он с нами, мы бы здесь не сидели
bool CRusSemStructure::TryClauseConditionalImperative(long ClauseRuleNo, long ClauseNo1, long ClauseNo2)
{
    if (!m_Clauses[ClauseNo2].m_HasParticleBY)
        return false;

    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    if (Nodes1.size() != 1)
        return false;
    if (!m_Nodes[Nodes1[0]].HasOneGrammem(rImperative))
        return false;
    long SubjNodeNo = GetRusSubj(Nodes1[0]);
    if (SubjNodeNo == -1)
        return false;
    if (!CheckDirection(Nodes1[0], SubjNodeNo, ">>"))
        return false;

    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes2.size() != 1)
        return false;

    AddRelation(CRusSemRelation(CValency("COND", A_C, GetRossHolder(Ross)), Nodes1[0], Nodes2[0], ""));
    m_Relations.back().m_ClauseRuleNo = ClauseRuleNo;

    return true;
};

// ПУСТЫХА + фрагмент с  союзом+ не Пустыха (без союза в начале, не деепричастие, не причастие)
// Примеры:
// Теперь, когда все честные  люди рушат дома, ты сидишь дома.
// Мальчик, который вышел из дома, был в шляпе.
// Дом, где я жил, был стар.
bool IsMotherLandForPustycha(const CRusSemStructure& S, long ClauseNo)
{
    long ClauseType = S.m_Clauses[ClauseNo].m_ClauseType;

    if ((ClauseType == ADVERB_PARTICIPLE_T) || (ClauseType == PREDK_T) || (ClauseType == INFINITIVE_T) ||
        (ClauseType == PARTICIPLE_T) || (ClauseType == UnknownSyntaxElement))
        return false;

    if (S.GetSubordConjFromTheBegining(ClauseNo) != 0)
        return false;
    if (S.GetKOTORYJorKAKOJ(ClauseNo) != -1)
        return false;

    return true;
};

struct CMotherLandHyp
{
    const CRusSemStructure& m_Parent;
    long m_MainClauseNo;
    long m_PustychaClauseNo;
    long m_Distance;

    // полил сильный дождь, обложной, но я не хотел оставаться здесь.
    long m_bGleicheWithLastNoun;

    // он был больше сторож, чем учитель.
    bool m_bCompAdjAndCHEM;

    // он был не сторожем, а учителем
    bool m_bNegAndSOJUZ_A;

    CMotherLandHyp(const CRusSemStructure& Parent, long MainClauseNo, long PustychaClauseNo, bool bGleicheWithLastNoun,
                   bool bCompAdjAndCHEM, bool bNegAndSOJUZ_A)
        : m_Parent(Parent)

    {

        m_MainClauseNo = MainClauseNo;
        m_PustychaClauseNo = PustychaClauseNo;
        m_bGleicheWithLastNoun = bGleicheWithLastNoun;
        m_bCompAdjAndCHEM = bCompAdjAndCHEM;
        m_bNegAndSOJUZ_A = bNegAndSOJUZ_A;
        m_Distance = 10000;
        for (int i = 0; i < Parent.m_Nodes.size(); i++)
            for (int j = i + 1; j < Parent.m_Nodes.size(); j++)
                if ((Parent.m_Nodes[i].m_ClauseNo == MainClauseNo) &&
                    (Parent.m_Nodes[j].m_ClauseNo == PustychaClauseNo))
                {
                    long Dist = abs(Parent.m_Nodes[i].GetMinWordNo() - Parent.m_Nodes[j].GetMinWordNo());
                    m_Distance = min(m_Distance, Dist);
                };
    };

    long GetDistance() const { return m_Distance; };

    long GetWeightOfHypot() const
    {
        return GetDistance() - (m_bGleicheWithLastNoun ? 1 : 0) - (m_bCompAdjAndCHEM ? 2 : 0) -
               (m_bNegAndSOJUZ_A ? 2 : 0);
    };

    bool operator<(CMotherLandHyp& X) const { return GetWeightOfHypot() < X.GetWeightOfHypot(); };
    bool operator==(CMotherLandHyp& X) const { return GetWeightOfHypot() == X.GetWeightOfHypot(); };
    CMotherLandHyp& operator=(const CMotherLandHyp& X)
    {
        m_MainClauseNo = X.m_MainClauseNo;
        m_PustychaClauseNo = X.m_PustychaClauseNo;
        m_Distance = X.m_Distance;
        m_bGleicheWithLastNoun = X.m_bGleicheWithLastNoun;
        m_bCompAdjAndCHEM = X.m_bCompAdjAndCHEM;
        m_bNegAndSOJUZ_A = X.m_bNegAndSOJUZ_A;
        return *this;
    };
};

bool IsSubordConj(std::string S)
{
    return (S == "ЧТО") || (S == "ГДЕ") || (S == "КОГДА") || (S == "ЧТОБЫ") || (S == "ПОЧЕМУ") || (S == "КАК") ||
           (S == "КОТОРЫЙ") || (S == "КАКОЙ");
};

void FindAllMotherLandHypots(const CRusSemStructure& S, std::vector<CMotherLandHyp>& MotherLandHyps)
{
    for (long i = 0; i < S.m_Clauses.size(); i++)
        if (!S.m_Clauses[i].m_bBracketed)
            if ((S.m_Clauses[i].m_ClauseType == UnknownSyntaxElement)
                // "дом краше, сильнее и дольше  шалаша" - синтаксис делит  это предложение на две клаузы
                // поэтому попытаемся объединить  это предложение
                || ((S.m_Clauses[i].m_ClauseType == COMPARATIVE_T) && (S.GetCoordSimpleConj(i) != -1)))
            {

                // a clause with the zero copula is not a part of another clause ("но он здесь")
                if (S.GetZeroCopulaAdverb(i) != -1)
                    continue;
                // он был больше, чем учитель.
                long NodeNo = S.FindFirstNode(i);
                if (NodeNo == -1)
                    continue;
                bool StartWithCHEM = S.m_Nodes[NodeNo].IsLemma("ЧЕМ");
                bool StartWithSOJUZ_A = S.m_Nodes[NodeNo].IsLemma("А");
                bool StartWithSubord = (S.GetSubordConjFromTheBegining(i) != 0) || S.IsConjWord(NodeNo);

                /*
				Ищем клаузу, которая включает в себя текущую ПУСТЫХУ, если нашли, тогда
				считаем это лучшей гипотезой, напрмер:
				"она, в свою очередь, может сохранять исходные данные"
				Здесь "в свою очередь" в некотором варианте является пустыхой, которую нужно
				растворить в объемлющей эту пустыху клаузе.
				*/
                bool HasBiggerClause = false;
                if (S.m_Clauses[i].m_ClauseType == UnknownSyntaxElement)
                {
                    for (long k = 0; k < S.m_Clauses.size(); k++)
                        if (i != k)
                            if ((S.m_Nodes[S.m_Clauses[k].m_BeginNodeNo].GetMinWordNo() <
                                 S.m_Nodes[S.m_Clauses[i].m_BeginNodeNo].GetMinWordNo()) &&
                                (S.m_Nodes[S.m_Clauses[i].m_EndNodeNo - 1].GetMinWordNo() <
                                 S.m_Nodes[S.m_Clauses[k].m_EndNodeNo - 1].GetMinWordNo()))
                            {
                                HasBiggerClause = true;
                                MotherLandHyps.push_back(CMotherLandHyp(S, k, i, false, false, false));
                                break;
                            };
                };

                if (!HasBiggerClause)
                    for (long k = 1; ((i - k) >= 0) || ((i + k) < S.m_Clauses.size()); k++)
                    {
                        if ((i - k) >= 0)
                            if (!StartWithSubord || StartWithCHEM)
                                //  елси клауза начинается с подч. союза
                                // то налево ее не  надо подсоединять
                                // Например, "я знаю, что золото и серебро дороже меди "(1)
                                // если эту проверку отключить, то (1) станет одной клаузой
                                // кроме случая с союзом "чем", например, "Петя любит Васю больше, чем Иван"

                                // "чем" + a clause with a comparative: the comparative clause is the mother land even if
                                // it is a subordinate or a predicative clause ("понятно, что руководство развалит
                                // страну быстрее, чем все армии мира"), otherwise the conjunction "чем" (COMP)
                                // attaches the clause to the top of the main clause ("понятно")
                                if (IsMotherLandForPustycha(S, i - k) ||
                                    ((S.m_Clauses[i].m_ClauseType == COMPARATIVE_T || StartWithCHEM) &&
                                     S.ClauseHasCompAdj(i - k)))
                                    MotherLandHyps.push_back(
                                        CMotherLandHyp(S, i - k, i, false, StartWithCHEM && S.ClauseHasCompAdj(i - k),
                                                       StartWithSOJUZ_A && S.ClauseHasNegation(i - k)));

                        // "Девочка, как последняя дура,  заплакала"
                        // Нам надо проверить согласоание между "девочка" и "дура", толькот тогда мы
                        // вливаем пустыху с "как"  в главную клаузу.

                        if (S.m_Nodes[NodeNo].IsLemma("КАК"))
                            if ((i - k) >= 0)
                            {
                                long NounNodeNo1 = S.FindLeftClosestNode(NodeNo);
                                long NounNodeNo2 = S.GetDefiniteRightHostByNotWeakSynRelation(NodeNo + 1);
                                if ((NounNodeNo1 != -1) && (NounNodeNo2 != -1))
                                    if (S.m_pData->GetRusGramTab()->GleicheCaseNumber(
                                            S.m_Nodes[NounNodeNo2].m_GramCodes.c_str(),
                                            S.m_Nodes[NounNodeNo1].m_GramCodes.c_str()))
                                        MotherLandHyps.push_back(CMotherLandHyp(S, i - k, i, false, false, false));
                            };

                        if ((i + k) < S.m_Clauses.size())
                            if (IsMotherLandForPustycha(S, i + k))
                            {
                                NodeNo = S.FindFirstNode(i + k);
                                if (NodeNo == -1)
                                    continue;
                                if ((S.m_Nodes[NodeNo].IsPrimitive()) &&
                                    IsSubordConj(S.m_Nodes[NodeNo].m_Words[0].m_Lemma))
                                    continue;

                                // "Все остальное , что писали и говорили о любви , было не решением"
                                // Здесь нужно "Все остальное" отнести к "было не решением"
                                if (S.IsCoordConj(NodeNo))
                                    continue;

                                MotherLandHyps.push_back(CMotherLandHyp(S, i + k, i, false, false, false));
                            };
                    }
            };
};

// Объединение некоторых типов клауз, которые не были объединены на синтаксисе.
// "он шел медленно и печально" (на синтаксисе две клаузы)
// "дом краше, сильнее и дольше  шалаша" (на синтаксисе две клаузы)
// "он был больше, чем учитель." (на синтаксисе две клаузы)

void CRusSemStructure::FindMotherLandForPustycha()
{
    PrintNodes();

    std::vector<CMotherLandHyp> MotherLandHyps;

    FindAllMotherLandHypots(*this, MotherLandHyps);

    std::vector<VectorLong> Parents;
    Parents.resize(m_Clauses.size());
    for (int i = 0; i < MotherLandHyps.size(); i++)
        Parents[MotherLandHyps[i].m_PustychaClauseNo].push_back(i);

    for (int i = 0; i < m_Clauses.size(); i++)
        if (Parents[i].size() == 0)
            Parents[i].push_back(-1);

    VectorLong V; // текущий вариант
    V.resize(Parents.size());
    std::vector<VectorLong> Variants; // все возможные варианты
    GetCommonVariants(Parents, V, Variants, 0);
    long BestWeight = 1000;
    long BestVariantNo = -1;
    for (int i = 0; i < Variants.size(); i++)
    {
        long Weight = 0;
        for (size_t k = 0; k < m_Clauses.size(); k++)
            if (Variants[i][k] != -1)
            {
                Weight += MotherLandHyps[Variants[i][k]].GetWeightOfHypot();
                // проверка сильной проективности
                for (size_t j = 0; j < m_Clauses.size(); j++)
                    if (j != k)
                        if (Variants[i][j] != -1)
                        {
                            long F1 = MotherLandHyps[Variants[i][k]].m_MainClauseNo;
                            long F2 = MotherLandHyps[Variants[i][k]].m_PustychaClauseNo;
                            if (F1 > F2)
                                swap(F1, F2);
                            long G1 = MotherLandHyps[Variants[i][j]].m_MainClauseNo;
                            long G2 = MotherLandHyps[Variants[i][j]].m_PustychaClauseNo;
                            if (G1 > G2)
                                swap(G1, G2);
                            if (((F1 < G1) && (G1 < F2) && (F2 < G2)) || ((G1 < F1) && (F1 < G2) && (G2 < F2)))
                                Weight += 2;
                        };
            };

        if (Weight < BestWeight)
        {
            BestVariantNo = i;
            BestWeight = Weight;
        };
    };

    if (BestVariantNo != -1)
    {
        std::vector<CRusSemNode> SaveNodes;
        SetNodeToDeleteFalse();
        for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
            if (Variants[BestVariantNo][ClauseNo] != -1)
            {
                long MainClauseNo = MotherLandHyps[Variants[BestVariantNo][ClauseNo]].m_MainClauseNo;
                m_Clauses[MainClauseNo].m_AddedClauses.push_back(
                    CSyntaxClauseVariant(m_Clauses[ClauseNo].m_SyntaxClauseNo, m_Clauses[ClauseNo].m_ClauseVariantNo));

                for (long k = 0; k < m_Nodes.size(); k++)
                    if (IsInClause(k, ClauseNo))
                    {
                        SaveNodes.push_back(m_Nodes[k]);
                        MoveSynRelations(k, -((int)SaveNodes.size() + 1));
                        m_Nodes[k].m_bToDelete = true;
                        SaveNodes.back().m_ClauseNo = MainClauseNo;
                    };
            };
        DelNodesToDelete();
        for (long i = 0; i < SaveNodes.size(); i++)
        {
            long nd = InsertNode(SaveNodes[i]);
            MoveSynRelations(-(i + 2), nd);
        };
    };

    DeleteEmptyClauses();
};

/*
 1. Обрабатывает сочинительный союз  'и' в самом начале предложения.
 Удаляет его, если не нашлось другой клаузы, которая начинается с союза "и" (
 тогда есть подозрения на двойной союз)
 И оттуда видно  громадное поле.

 2. Обрабатываем случаи, когда союз "и" стоит перед подчинительным союзом,
 например,  "Иван ушел, и когда он закрыл дверь, все замерли."
*/
void CRusSemStructure::ProcessParticipleAndInTheFirstClause()
{
    // первая клауза
    long NodeNo = FindFirstNode(0);
    if (m_Nodes[NodeNo].IsLemma("НО") && CanBeDeleted(NodeNo))
    {
        m_bHasConjBut = true;
        DelNode(NodeNo);
        NodeNo = FindFirstNode(0);
    };
    if (NodeNo == -1)
        return;

    if ((m_Nodes[NodeNo].IsLemma("И") || m_Nodes[NodeNo].IsLemma("А")) && (NodeNo + 1 < m_Clauses[0].m_EndNodeNo) &&
        !m_Nodes[NodeNo + 1].IsWordForm(".") // не путать союз с инициалом
    )
    {
        // ищем двойной собюз
        long i = 1;
        for (; i < m_Clauses.size(); i++)
        {
            long NodeNo = FindFirstNode(i);
            if (m_Nodes[NodeNo].IsLemma("И"))
                break;
        };
        // если нашли двойной союз и...и, выходим из обработки
        if (CanBeDeleted(NodeNo))
            if ((i == m_Clauses.size()) || (m_Clauses.size() == 1))
            {
                m_Clauses[0].m_bHasParticleConjAnd = true;
                DelNode(NodeNo);
            }
    }
    // непервые клаузы
    for (long ClauseNo = 1; ClauseNo < m_Clauses.size(); ClauseNo++)
    {
        long NodeNo = FindFirstNode(ClauseNo);
        if (NodeNo + 1 < m_Clauses[ClauseNo].m_EndNodeNo)
            if (m_Nodes[NodeNo].IsLemma("И"))
                if (!m_Nodes[NodeNo + 1].IsWordForm(".")) // не путать союз с инициалом
                {
                    const CDictUnitInterp* Conj = m_Nodes[NodeNo + 1].GetInterp();
                    if (Conj != 0)
                        if (Conj->m_DictType == OborRoss)
                            if (m_pData->Oborottos[Conj->m_UnitNo].m_bRusSubConj)
                                if (CanBeDeleted(NodeNo))
                                {
                                    m_Clauses[ClauseNo].m_bHasParticleConjAnd = true;
                                    DelNode(NodeNo);
                                };
                };
    };
};

// процедура проходит по всем союзам "и" если из них не  выходит ни одной стрелки
// и в клаузе есть узлы кроме этого союза, тогда объявлемя, что этот союз частица
// например:
// "С такими воспоминаниями он и засыпал"
void CRusSemStructure::ProcessIsolatedParticipleAnd()
{
    for (long i = 0; i < m_Nodes.size(); i++)
        if ((m_Nodes[i].IsLemma("И") || m_Nodes[i].IsWordForm(",")) && (GetOutcomingRelationsCount(i, false) == 0) &&
            CanBeDeleted(i) && ((m_Nodes[i].m_ClauseNo == 0) || (i > m_Clauses[m_Nodes[i].m_ClauseNo].m_BeginNodeNo)) &&
            i + 1 < m_Nodes.size() && !m_Nodes[i + 1].IsWordForm(".") // не путать союз с инициалом

        )
        {
            if (m_Nodes[i].IsLemma("И"))
                m_Clauses[m_Nodes[i].m_ClauseNo].m_bHasParticleConjAnd = true;
            DelNode(i);
            i--;
        };
};

void CRusSemStructure::DeleteConjInTheBegining(long ClauseNo, CRusSemNode& FirstConjNode)
{
    long NodeNo = FindFirstNode(ClauseNo);
    if (NodeNo == -1)
        return;
    const CDictUnitInterp* Conj = m_Nodes[NodeNo].GetInterp();
    if (Conj == 0)
        return;
    if (Conj->m_DictType != OborRoss)
        return;
    if (!m_pData->Oborottos[Conj->m_UnitNo].m_bRusSubConj && !m_pData->Oborottos[Conj->m_UnitNo].m_bRusCoordConj)
        return;
    // a coordinating conjunction that is also parenthetical ("Однако он ушел") starts the sentence: there is nothing
    // to coordinate, the node stays and fills its valency (MODL in the oborot dictionary)
    if ((ClauseNo == 0) && m_pData->Oborottos[Conj->m_UnitNo].m_bRusIntrExpr)
        return;

    if (CanBeDeleted(NodeNo))
    {
        FirstConjNode = m_Nodes[NodeNo];
        DelNode(NodeNo);
    }
};

void CRusSemStructure::ApplyClauseRulesOnly(std::vector<PairOfLong>& ClausePairs)
{
    for (const auto& clausePair : ClausePairs)
        if (!AreConnectedClauses(clausePair.first, clausePair.second))
        {
            long ClauseNo = clausePair.first;

            for (size_t RuleNo = 0; RuleNo < m_ClauseRules.size(); RuleNo++)
            {
                if (m_Clauses[clausePair.second].m_HostClause != -1)
                    break;

                if (m_ClauseRules[RuleNo].m_Direction == LeftToRight)
                {
                    if ((((*this).*(m_ClauseRules[RuleNo].m_Rule))(RuleNo, ClauseNo, clausePair.second)))
                    {
                        m_Clauses[clausePair.second].m_HostClause = ClauseNo;
                        m_Clauses[clausePair.second].m_ClauseRuleNo = RuleNo;
                    };

                    if (m_Clauses[clausePair.second].m_HostClause != -1)
                        break;
                }
                else if (((*this).*(m_ClauseRules[RuleNo].m_Rule))(RuleNo, clausePair.second, ClauseNo))
                {
                    m_Clauses[ClauseNo].m_HostClause = clausePair.second;
                    m_Clauses[ClauseNo].m_ClauseRuleNo = RuleNo;

                    break;
                };
            }
        };
};

bool CRusSemStructure::ClausesHaveCommonSituation(long ClauseNo1, long ClauseNo2) const
{
    std::vector<long> Nodes1;
    GetClauseRootsWithoutDeleted(ClauseNo1, Nodes1);
    std::vector<long> Nodes2;
    GetClauseRootsWithoutDeleted(ClauseNo2, Nodes2);
    if (Nodes1.size() == 0)
        return false;
    if (Nodes2.size() == 0)
        return false;
    // берем последний узел, поскольку в начале могут стоять разные союзы
    const CRusSemNode& RootNode1 = m_Nodes[Nodes1.back()];
    const CRusSemNode& RootNode2 = m_Nodes[Nodes2.back()];
    for (const auto& connectedSit_ : RootNode1.m_ConnectedSits)
        for (const auto& connectedSit : RootNode2.m_ConnectedSits)
            if (connectedSit_.m_UnitStr == connectedSit.m_UnitStr)
                return true;
    return false;
};

/*
рассматриваем случаи типа
 "Он умер, и хоть я не огорчился , все бросились меня утешать."
 "Он еще с утра был недоволен, и когда лорд Джон заговорил о планах, профессор не выдержал."
 где по обычному алгоритму в среднюю клаузу втыкается две стрелки (из вдух крайних).
 Это запрещено, поскольку получается не дерево.
 Поэтому переводим сочинительную стрелку от первой к последней клаузе.

*/
void CRusSemStructure::CorrectClauseRelations1()
{
    for (long i = 0; i < m_Relations.size(); i++)
        for (long k = i + 1; k < m_Relations.size(); k++)
            if (m_Relations[i].m_TargetNodeNo == m_Relations[k].m_TargetNodeNo)
                if ((m_Relations[i].m_ClauseRuleNo != -1) &&
                    (m_ClauseRules[m_Relations[i].m_ClauseRuleNo].m_Name == "сочинение"))
                    if ((m_Relations[k].m_ClauseRuleNo != -1) &&
                        (m_ClauseRules[m_Relations[k].m_ClauseRuleNo].m_Name == "подчинение (справа налево)"))
                    {
                        m_Nodes[m_Relations[i].m_TargetNodeNo].m_IncomRelsCount--;
                        m_Relations[i].m_TargetNodeNo = m_Relations[k].m_SourceNodeNo;
                        m_Nodes[m_Relations[i].m_TargetNodeNo].m_IncomRelsCount++;
                        long ClauseNo = m_Nodes[m_Relations[k].m_SourceNodeNo].m_ClauseNo;
                        m_Clauses[ClauseNo].m_HostClause = m_Nodes[m_Relations[i].m_SourceNodeNo].m_ClauseNo;
                        m_Clauses[ClauseNo].m_ClauseRuleNo = m_Relations[i].m_ClauseRuleNo;
                    };
};

void CRusSemStructure::ApplyClauseRules(long GapSize)
{
    try
    {
        StartTimer("Clause relations", 0);

        SetUseTrue();

        //получения множества всех границ клауз
        std::vector<long> Nodes;
        GetAllTextOrderedNodes(Nodes);
        std::vector<PairOfLong> ClausePairs;

        for (long i = 0; i + 1 < Nodes.size(); i++)
            if ((m_Nodes[Nodes[i]].m_ClauseNo != m_Nodes[Nodes[i + 1]].m_ClauseNo) &&
                !HaveOnlyPunctBetween(Nodes[i], Nodes[i + 1], ';'))
                ClausePairs.push_back(PairOfLong(m_Nodes[Nodes[i]].m_ClauseNo, m_Nodes[Nodes[i + 1]].m_ClauseNo));

        if (GapSize > 1)
            for (long i = 0; i < m_Clauses.size(); i++)
                for (long k = i + 1; (k < m_Clauses.size()) && (k - i < GapSize); k++)
                    ClausePairs.push_back(PairOfLong(i, k));

        for (auto& clause : m_Clauses)
        {
            clause.m_HostClause = -1;
            clause.m_ClauseRuleNo = -1;
        };

        ApplyClauseRulesOnly(ClausePairs);

        // Проходим по всем парам клауз, находим цепочки клауз X1,,,, Xn,которые связаны сочинительными
        // союзами, например, для фразы "если ты пришел и я ушел, то ты уйдешь"
        // X1 будет равен "если ты пришел", а X2 будет равен "и я ушел".
        // Берем последнюю клаузу из этого перечня (Xn). Находим все пары <Xn, Y>, которые
        // вошли в предыдущий перечень пар клауз (ClausePairs). Строим новый перечень пар
        // NewClausePairs, куда включаем пары вида <X1, Y>. Таким образом, для всех старых пар клауз
        // вида <Xn, Y> строим множество новых пар <X1, Y>, запускаем правила
        // для полученных пар. Таким образом, мы запускаем правила от первого члена однородного ряда,
        // перепрыгивая через остальные члены однородного ряда.
        // Пример: "если ты пришел и я ушел, то ты уйдешь"
        std::vector<PairOfLong> NewClausePairs;

        for (long i = 0; i < ClausePairs.size(); i++)
            if (AreConnectedClauses(ClausePairs[i].first, ClausePairs[i].second) &&
                (m_Clauses[ClausePairs[i].second].m_ClauseRuleNo != -1) &&
                (m_ClauseRules[m_Clauses[ClausePairs[i].second].m_ClauseRuleNo].m_Name == "сочинение"))
            {
                //определяем цепочку X1, Xn, сейчас пока Х1 = m_Nodes[BorderNodePairs[i].first].m_ClauseNo
                long Xi = ClausePairs[i].second;
                for (long Cnt = 0; Cnt < 10; Cnt++)
                {
                    long k = 0;
                    for (; k < ClausePairs.size(); k++)
                        if (AreConnectedClauses(ClausePairs[k].first, ClausePairs[k].second) &&
                            (m_Clauses[ClausePairs[k].second].m_ClauseRuleNo != -1) &&
                            (m_ClauseRules[m_Clauses[ClausePairs[k].second].m_ClauseRuleNo].m_Name == "сочинение") &&
                            (Xi == ClausePairs[k].first))
                            break;

                    if (k == ClausePairs.size())
                        break;
                    Xi = ClausePairs[k].second;
                };

                // теперь Хn = Хi, последний член в цепочке X1,,,, Xn
                for (long k = 0; k < ClausePairs.size(); k++)
                    if (!AreConnectedClauses(ClausePairs[k].first, ClausePairs[k].second) &&
                        (Xi = ClausePairs[k].first))
                        NewClausePairs.push_back(PairOfLong(ClausePairs[i].first, ClausePairs[k].second));
            };

        ApplyClauseRulesOnly(NewClausePairs);

        // Проходим всем клаузам, которые начинаются с сочинительного союза, если среди предыдущих клауз
        // есть ровно одна клауза, которая имеет с ней общую ситуацию, тогда проводим сочинительную связь с этой клаузой,
        // а старую связь разрушаем
        for (int i = 0; i < m_Clauses.size(); i++)
            if (GetClauseCoordSimpleConj(i) != -1)
            {
                std::vector<long> Clauses;
                for (long j = 0; j < i; j++)
                    /*
					этот if весьма сомнителен
					*/
                    if ((m_Clauses[j].m_ClauseRuleNo == -1) ||
                        (m_ClauseRules[m_Clauses[j].m_ClauseRuleNo].m_Name == "сочинение"))
                        if (ClausesHaveCommonSituation(i, j))
                            Clauses.push_back(j);

                if (Clauses.size() == 1)
                {
                    std::vector<long> Rels;
                    GetIncomingClauseRelations(i, Rels);
                    DeleteRelations(Rels, "ApplyClauseRules");
                    NewClausePairs.clear();
                    NewClausePairs.push_back(PairOfLong(Clauses[0], i));
                    m_Clauses[i].m_HostClause = -1;
                    m_Nodes[GetClauseCoordSimpleConj(i)].m_bToDelete = false;
                    ApplyClauseRulesOnly(NewClausePairs);
                };
            };

        CorrectClauseRelations1();

        EndTimer("Clause relations");
    }
    catch (...)
    {
        ErrorMessage("ApplyClauseRules failed");
        LOGE << "ApplyClauseRules failed";
        throw;
    };
};

/*
  порядок на правилах такой:
   1. неомонимичные коннекторы: TryClauseDeeprichastie,  TryClausePrichastie,
   2. обработка  межклаузных валентностей от конкретного к более общему:
				TryClauseCHTO_WITH_ANIMAT
				TryClauseCHTOBY_GG
				TryClauseConjWord
				TryClauseAnaphoricSubordWithoutAntecedent
   3. обработка  межклаузных невалентных связей
				TryClauseSubordConj
				TryClauseSubordDoubleConj
				TryClauseCoordSimpleConj
				TryClauseKOTORYJ
   4. потом связи, которые иуьт слева направо (предыдущие шли в другую сторону)
   5. потом связи, которые не имеют союзного оформления:
				TryClauseConditionalImperative
				TryClauseZeroSubordWithoutAntecedent
*/

CRusSemStructure::CRusSemStructure()
{
    // the timers of the stages (the tab "Statistics" of rossdev) are off: a string, a map and clock() for every weight
    // of every tree variant took 7% of TestSeman
    m_bTimeSpanHolderEnabled = false;
    m_SentenceCount = 0;
    m_ClauseConnectionType = ProminentClauseRules;
    // наверно, он ушел
    {
        CSemanClauseRule N(&CRusSemStructure::TryClauseParenthesis, LeftToRight, "вводное");
        m_ClauseRules.push_back(N);
    }

    //"приостановить разорительную для меня реформу"
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseNSO, LeftToRight, "НСО"));
    // "Проживающая в США диаспора помогает": the НСО clause is the first one, its host is to the right
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseNSO, RightToLeft, "НСО(справа налево)"));

    // он ушел, наверно
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseParenthesis, RightToLeft, "вводное(справо налево)"));

    // я плыл, улыбаясь.
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseDeeprichastie, LeftToRight, "деепричастие"));

    // я люблю тебя, сделавшего меня
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClausePrichastie, LeftToRight, "причастный оборот"));

    // улыбаясь, я плыл
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseDeeprichastie, RightToLeft, "деепричастие"));

    // он знал, что будет улыбаться
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseCHTO_WITH_ANIMAT, LeftToRight, "что+SUB(ANIM)"));
    // я помню о том, что ты сказал это сделал("что" - союз), но есть соотносительное слово
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseCHTO_TOT_Dop, LeftToRight, "подчинение (что+ГГ)"));

    // я хотел,  чтобы ты ушел
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseCHTOBY_GG, LeftToRight, "чтобы(что)+ГГ"));

    // я знаю, когда ты придешь
    // я знаю то, что ты скажешь
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseConjWord, LeftToRight, "подчинение с союзн. словом"));

    // я знаю, что ты знаешь ("что" - член предложения)
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseAnaphoricSubordWithoutAntecedent, LeftToRight,
                                             "подчинение (что+ГГ)"));

    // я сделал это, потому что ты сделал это.
    //  я мыл посуду, когда ты пришел
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseSubordConj, LeftToRight, "подчинение с союзом"));

    // если ты сделаешь это, то я умру.
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseSubordDoubleConj, LeftToRight, "подчинение(дв.союз)"));

    // мы думали, а вы  плясали
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseCoordSimpleConj, LeftToRight, "сочинение"));

    // Вчера рухнул дом, который построил Джек, .
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseKOTORYJ, LeftToRight, "определение (который)"));
    // когда ты пришел, я мыл посуду
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseConjWord, RightToLeft, "подчинение (союзн.слово, справа налево)"));

    // что ты знаешь, я знаю,  ("что" - член предложения)
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseAnaphoricSubordWithoutAntecedent, RightToLeft,
                                             "подчинение (что+ГГ, справа налево)"));

    // потому что ты сделал это, я сделал это.
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseSubordConj, RightToLeft, "подчинение (справа налево)"));
    // Будь он с нами, мы бы здесь не сидели
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseConditionalImperative, LeftToRight,
                                             "императив в условной клаузе"));
    // я знаю, ты ушел
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseZeroSubordWithoutAntecedent, LeftToRight, "подчинение (0+ГГ)"));
    // говорят вот что: китайцы не обживаются
    m_ClauseRules.push_back(CSemanClauseRule(&CRusSemStructure::TryClauseColon, LeftToRight, "примыкание (двоеточие)"));
    // я ушел, ты пришел
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryClauseSimpleComma, LeftToRight, "сочинение (запятая)"));
    // я ушел (ты пришел)
    m_ClauseRules.push_back(
        CSemanClauseRule(&CRusSemStructure::TryBracketClause, LeftToRight, "примыкание со скобками"));
    m_bShouldBeStopped = false;
}

long CRusSemStructure::GetClauseFirstWordNo(long ClauseNo) const
{
    return m_Nodes[m_Clauses[ClauseNo].m_BeginNodeNo].m_Words[0].m_WordNo;
};

long CRusSemStructure::GetClauseLastWordNo(long ClauseNo) const
{
    for (int i = m_Clauses[ClauseNo].m_EndNodeNo - 1; i >= m_Clauses[ClauseNo].m_BeginNodeNo; i--)
        if (m_Nodes[i].IsWordContainer())
            return m_Nodes[i].m_Words.back().m_WordNo;

    return -1;
};

void CRusSemStructure::InsertNodeAsSubject(long RootNodeNo, CRusSemNode SubjNode)
{
    long WordNo = m_Nodes[RootNodeNo].m_Words[0].m_WordNo;
    FreeWordNo(WordNo);
    SubjNode.m_Words[0].m_WordNo = WordNo;
    SubjNode.m_ClauseNo = m_Nodes[RootNodeNo].m_ClauseNo;
    CValency V = m_Nodes[RootNodeNo].m_Vals[0];
    /*
	 поскольку мы вставляем узел перед RootNodeNo, RootNodeNo нужно увеличить на единицу
	*/
    CRusSemRelation R(V, RootNodeNo + 1, InsertNode(SubjNode), "подл");
    AddRelation(R);
};

// "он помнит очень мало из того, что прочитал"
// "Я ненавижу себя за то, что принял участие в тех соревнованиях
//  Восстанавливаем  подлежащее из предыдущей клаузы, если подлежащего нет.
// the first word of a clause that stays without a host after the clause rules depends on the top of its clause: a
// conjunction without a main clause ("Потому что ... мы были привлекательной страной": mark in UD), an introductory
// word that was not attached ("Впрочем, нарушение порядка - не единственный момент", "Разумеется, остальное надо
// выплачивать")
// a node of one punctuation mark ("," "-" "(")
bool CRusSemStructure::IsPunctuationNode(long NodeNo) const
{
    const CRusSemNode& N = m_Nodes[NodeNo];
    return N.IsPrimitive() && (N.m_Words[0].m_Poses == 0) && (N.m_Words[0].GetWord().length() == 1) &&
           ispunct((unsigned char)N.m_Words[0].GetWord()[0]);
};

// "Но больше всего - здравого смысла", "Больше всего вопросов связано с уровнем жизни": the oborot "больше всего" (an
// adverb of measure, SF DEGREE and QUANTOR in Obor: "больше всего", "меньше всего") does not govern the counted noun, a genitive without a
// preposition and without a host in the clause takes it as "много домов" (ДОМОВ -QUANTIT-> МНОГО); SynTagRus: the
// genitive is nsubj of "больше" (as "Работы много", "Денег нет")
void CRusSemStructure::AttachGenitiveToComparativeMeasure()
{
    for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
    {
        const CRusSemClause& C = m_Clauses[ClauseNo];
        long Measure = -1;
        for (long i = C.m_BeginNodeNo; i < C.m_EndNodeNo && Measure == -1; i++)
            if (m_Nodes[i].IsWordContainer() && m_Nodes[i].GetType() == OborRoss && m_Nodes[i].m_Words.size() > 1 &&
                HasSemFetPro(m_Nodes[i], "DEGREE") && HasSemFetPro(m_Nodes[i], "QUANTOR"))
                Measure = i;
        if (Measure == -1)
            continue;
        for (long i = C.m_BeginNodeNo; i < C.m_EndNodeNo; i++)
            if (i != Measure && m_Nodes[i].IsWordContainer() && HasRichPOS(i, NOUN) && !m_Nodes[i].HasSomePrep() &&
                m_Nodes[i].HasOneGrammem(rGenitiv) && !m_Nodes[i].HasOneGrammem(rNominativ) &&
                GetIncomingRelations(i, false).m_RelsCount == 0)
            {
                AddRelation(CRusSemRelation(CValency("QUANTIT", A_C), i, Measure, "QUANTIT"));
                break;
            }
    }
};

void CRusSemStructure::AttachClauseStartOrphans()
{
    for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
    {
        const CRusSemClause& C = m_Clauses[ClauseNo];
        long First = -1;
        for (long i = C.m_BeginNodeNo; i < C.m_EndNodeNo && First == -1; i++)
            if (m_Nodes[i].IsWordContainer() && !IsPunctuationNode(i))
                First = i;
        if (First == -1)
            continue;
        if (GetIncomingRelations(First, false).m_RelsCount > 0)
            continue;
        std::vector<long> Roots;
        GetClauseRootsWithoutDeleted(ClauseNo, Roots);
        Roots.erase(std::remove(Roots.begin(), Roots.end(), First), Roots.end());
        if (Roots.empty())
            continue;
        long Top = GetMainRoot(*this, ClauseNo, Roots);
        if (Top == -1 || Top == First)
            continue;
        AddRelation(CRusSemRelation(CValency("PROPERT", A_C), Top, First, "примык"));
    }
};

// the garbage collector: the roots of a clause without a host but the main one are hung on it ("Собственно, их банным
// процедурам я и обязан": ПРОЦЕДУРАМ was lost), a genitive without a preposition on the nearest noun before it
// ("дорога Армении"); not the edges of the semantic graph (not translated), printed as garbage_relations for the
// metric, as in UD every word has a head (dev2 F1 0.803 -> 0.809, dev1 0.900); not the function words, the adjectives
// (their host is a noun), the words of a lexical function ("роль" of "играть") and a root whose relations lead into the
// tree of the main root ("СМЫСЛА -QUANTIT-> БОЛЬШЕ ВСЕГО")
std::vector<CRusSemRelation> CRusSemStructure::GetGarbageRelations() const
{
    std::vector<CRusSemRelation> Result;
    auto Reachable = [this](long From) {
        std::set<long> R;
        std::vector<long> Stack{From};
        while (!Stack.empty())
        {
            long n = Stack.back();
            Stack.pop_back();
            if (!R.insert(n).second)
                continue;
            for (const auto& rel : m_Relations)
                if (rel.m_SourceNodeNo == n)
                    Stack.push_back(rel.m_TargetNodeNo);
        }
        return R;
    };
    for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
    {
        std::vector<long> Roots;
        GetClauseRootsWithoutDeleted(ClauseNo, Roots);
        if (Roots.size() < 2)
            continue;
        long Top = GetMainRoot(*this, ClauseNo, Roots);
        if (Top == -1 || !m_Nodes[Top].IsWordContainer() || HasRichPOS(Top, PARTICLE))
            continue;
        std::set<long> TopTree = Reachable(Top);
        for (long r : Roots)
        {
            if (r == Top || !m_Nodes[r].IsWordContainer() || IsPunctuationNode(r) || HasRichPOS(r, ADJ_FULL) ||
                HasRichPOS(r, PRONOUN_P) || HasRichPOS(r, NUMERAL_P) || HasRichPOS(r, PARTICLE) ||
                HasRichPOS(r, CONJ) || HasRichPOS(r, PREP) || GetIncomingRelations(r, false).m_RelsCount > 0)
                continue;
            if (std::any_of(m_LexFuncts.begin(), m_LexFuncts.end(), [r](const CLexFunctRel& l) {
                    return l.m_SourceNodeNo == r || l.m_TargetNodeNo == r;
                }))
                continue;
            std::set<long> Tree = Reachable(r);
            if (std::any_of(Tree.begin(), Tree.end(), [&](long n) { return n != r && TopTree.count(n); }))
                continue;
            long Host = Top;
            if (HasRichPOS(r, NOUN) && !m_Nodes[r].HasSomePrep() && m_Nodes[r].HasOneGrammem(rGenitiv) &&
                !m_Nodes[r].HasOneGrammem(rNominativ))
                for (long n = r - 1; n >= m_Clauses[ClauseNo].m_BeginNodeNo; n--)
                    if (m_Nodes[n].IsWordContainer() && HasRichPOS(n, NOUN))
                    {
                        Host = n;
                        break;
                    }
            Result.push_back(CRusSemRelation(CValency("PROPERT", A_C), Host, r, "garbage"));
        }
    }
    // the top of a clause without a host after a dash or a colon is hung on the top of the first such clause, the root
    // of the sentence ("Ответа не получили - запрос перенаправили в японский офис Sony": ПЕРЕНАПРАВИЛИ -> ПОЛУЧИЛИ; SynTagRus: a verb
    // in parataxis depends on the root of the sentence 4930 times, on another word 2911 times)
    long SentRoot = -1;
    std::vector<long> ClauseOrder(m_Clauses.size());
    std::iota(ClauseOrder.begin(), ClauseOrder.end(), 0);
    std::sort(ClauseOrder.begin(), ClauseOrder.end(), [this](long a, long b) {
        return m_Clauses[a].m_BeginNodeNo < m_Clauses[b].m_BeginNodeNo;
    });
    for (long ClauseNo : ClauseOrder)
    {
        std::vector<long> Roots;
        GetClauseRootsWithoutDeleted(ClauseNo, Roots);
        if (Roots.empty())
            continue;
        long Top = GetMainRoot(*this, ClauseNo, Roots);
        if (Top == -1 || !m_Nodes[Top].IsWordContainer() || IsPunctuationNode(Top) ||
            GetIncomingRelations(Top, false).m_RelsCount > 0 ||
            std::any_of(Result.begin(), Result.end(), [Top](const CRusSemRelation& r) { return r.m_TargetNodeNo == Top; }))
            continue;
        if (SentRoot == -1)
        {
            SentRoot = Top;
            continue;
        }
        // only a clause after a dash or a colon (all the clauses: dev3 14 right of 45 new relations, F1 0.808 -> 0.805):
        // an unattached subordinate clause has its host nearby ("Мадиев
        // озвучил, чего опасается Sony: компания видит риск в том, что граждане стран, где ей запрещено работать, ...":
        // КОМПАНИЯ ВИДИТ, not ЗАПРЕЩЕНО)
        long First = -1;
        for (long i = m_Clauses[ClauseNo].m_BeginNodeNo; i < m_Clauses[ClauseNo].m_EndNodeNo && First == -1; i++)
            if (m_Nodes[i].IsWordContainer() && !IsPunctuationNode(i))
                First = i;
        if (First == -1)
            continue;
        long FirstWordNo = m_Nodes[First].GetMinWordNo();
        // the punctuation marks are kept in CRusSemWord::m_PostPuncts of the word before them
        bool bAfterDash = false;
        for (const auto& N : m_Nodes)
            for (const auto& W : N.m_Words)
                if (W.m_WordNo != -1 && W.m_WordNo < FirstWordNo && FirstWordNo - W.m_WordNo <= 2 &&
                    (W.m_PostPuncts.find("—") != std::string::npos || W.m_PostPuncts.find("-") != std::string::npos ||
                     W.m_PostPuncts.find(":") != std::string::npos))
                    bAfterDash = true;
        if (bAfterDash)
            Result.push_back(CRusSemRelation(CValency("PROPERT", A_C), SentRoot, Top, "garbage"));
    }
    return Result;
};

long CRusSemStructure::CreateDefaultSubjectFromPreviousClause()
{
    long Bonus = 0;
    long PrevSubjNodeNo = -1;

    for (long ClauseNo = 0; ClauseNo < m_Clauses.size(); ClauseNo++)
    {
        std::vector<long> Roots;
        GetClauseRoots(ClauseNo, Roots);
        if (Roots.size() != 1)
        {
            PrevSubjNodeNo = -1;
            continue;
        };
        long SubjNodeNo = GetRusSubj(Roots[0]);
        if ((PrevSubjNodeNo != -1) && m_Nodes[Roots[0]].IsWordContainer() && (m_Nodes[Roots[0]].m_Vals.size() > 0) &&
            (SubjNodeNo == -1) && HasRichPOS(Roots[0], VERB)       // деепричастия и инфинитивы отсекаем
            && ((m_Nodes[Roots[0]].GetGrammems() & rAllTimes) > 0) //чистые императивы отсекаем
            && m_pData->GetRusGramTab()->GleicheSubjectPredicate(m_Nodes[PrevSubjNodeNo].m_GramCodes.c_str(),
                                                                 m_Nodes[Roots[0]].m_GramCodes.c_str())
            /* если клауза сочинена, тогда не надо восстанавливать подлежащее*/
            // by a conjunction only ("Президент выслушал вопрос и пообещал ответить": "and promised", not "and he
            // promised"); a clause after a comma ("сочинение (запятая)") takes it ("..., выясняет его отношение":
            // "he learns", not "is learned"); the check substr(0, 9) was of the single-byte encoding, never true
            && ((m_Clauses[ClauseNo].m_ClauseRuleNo == -1) ||
                (m_ClauseRules[m_Clauses[ClauseNo].m_ClauseRuleNo].m_Name != "сочинение"))

        )
        {
            InsertNodeAsSubject(Roots[0], CreateAnaphoricPronoun(PrevSubjNodeNo));

            // уменьшаем вес этого варианта предложения, поскольку мы нанли подлежащее; the missing subject was counted
            // twice: in the weight of the clause and by GetStructureWeight for the whole sentence ("он знал, что будет
            // скучать по ней": ЧТО СОЮЗ with the restored subject must beat ЧТО МС as the subject of СКУЧАТЬ)
            if (!m_AlreadyBuiltClauseVariants.empty() && !m_AlreadyBuiltClauseVariants[0].m_BestLexVariants.empty())
                Bonus -= 2 * m_AlreadyBuiltClauseVariants[0].m_BestLexVariants[0].m_BestValue.GetWeightCoef(
                    ObligatoryValencyViolation);
        };
        PrevSubjNodeNo = SubjNodeNo;
    };

    // если в первой клузе нет субъекта, тогда
    // попытаемся восстановить его по глагольной форме
    // например, "иду, курю" или
    // "Поздравляем Вас с покупкой электронного словаря"
    std::vector<long> Roots;
    GetClauseRootsWithoutDeleted(0, Roots);
    if (Roots.size() == 1)
    {
        long SubjNodeNo = GetRusSubj(Roots[0]);
        if ((SubjNodeNo == -1) && HasRichPOS(Roots[0], VERB) // деепричастия и инфинитивы отсекаем
            && ((m_Nodes[Roots[0]].GetGrammems() & rAllTimes) == _QM(rPresentTense)) //чистые императивы отсекаем
            && (m_Nodes[Roots[0]].m_Vals.size() > 0)
            //  это не должно быть приглас. накл. тип "идем в лес!"
            && !m_Nodes[Roots[0]].HasRelOperator("_пригласит_наклонение"))
        {
            std::string Lemma;
            if (m_Nodes[Roots[0]].HasOneGrammem(rFirstPerson))
            {
                if (m_Nodes[Roots[0]].HasOneGrammem(rSingular))
                    Lemma = "Я";
                else
                    Lemma = "МЫ";

                // уменьшаем вес этого варианта предложения, поскольку мы нанли подлежащее
                if (!m_AlreadyBuiltClauseVariants.empty() && !m_AlreadyBuiltClauseVariants[0].m_BestLexVariants.empty())
                    Bonus -= m_AlreadyBuiltClauseVariants[0].m_BestLexVariants[0].m_BestValue.GetWeightCoef(
                        ObligatoryValencyViolation);

                InsertNodeAsSubject(Roots[0], CreatePronounByLemma(Lemma));
            };
        }
    };

    return Bonus;
};
