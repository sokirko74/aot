/////////////////////////////////////////////////////////////////////////////
// Заполнение слота "CEnglishEquivMap& mapRNodeToENode"
// Поиск английских эквивалентов.
// Описание лежит в "l:\documents\Алгоритм перевода русского слова в английское на трансфере.lnk"

#include "StdAfx.h"
#include "seman/SemanLib/LexFuncts.h"
#include "seman/SemanLib/HierarchyHolder.h"
/////////////////////////////////////////////////////////////////////////////
// ищет  в значениях поля  RUS словаря  type русский вход RusEquivToEngArticleNo,// все словарные статьи, которые содержат такое значение, помещаются в engEquivs

bool CEngSemStructure::FindEnglishEquivHelper(std::vector<CEngInterp>& engEquivs,
                                              const CEngUnitNoToRusUnit RusEquivToEngArticleNo, DictTypeEnum type)
{
    bool bFlag = false;
    bool bFound = false;
    std::vector<CEngUnitNoToRusUnit>& equivs = m_pData->GetRusEquivIndexes(type);
    std::vector<CEngUnitNoToRusUnit>::const_iterator iter =
        lower_bound(equivs.begin(), equivs.end(), RusEquivToEngArticleNo);
    do
    {
        bFlag = (iter != equivs.end()) && (*iter == RusEquivToEngArticleNo);

        if (bFlag)
        {
            CEngInterp EngEquiv;
            EngEquiv.m_DictType = type;
            EngEquiv.m_UnitNo = (*iter).m_EngUnitNo;
            engEquivs.push_back(EngEquiv);
        }
        iter++;
    } while (bFlag);

    return (engEquivs.size() > 0);
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::FindEnglishEquiv(std::vector<CEngInterp>& engEquivs, const std::string& rus_lemma,
                                        BYTE MeanNum /* = 10*/, DictTypeEnum EngDictType /* = Aoss*/)
{
    CEngUnitNoToRusUnit RusEquivToEngArticleNo;
    RusEquivToEngArticleNo.m_RusUnitStr = rus_lemma;
    RusEquivToEngArticleNo.m_RusMeanNum = MeanNum;
    // сначала ищем с указанным номером значения
    if (!FindEnglishEquivHelper(engEquivs, RusEquivToEngArticleNo, EngDictType))
    {
        // потом, если не  нашли, то - с любым номером значения.
        if (MeanNum < 10)
        {
            RusEquivToEngArticleNo.m_RusMeanNum = 10;
            FindEnglishEquivHelper(engEquivs, RusEquivToEngArticleNo, EngDictType);
        }
    }
}

/////////////////////////////////////////////////////////////////////////////
// основная функция  нахождения эквивалентов

void CEngSemStructure::FindEnglishEquivMain(CEnglishEquivMap& mapRNodeToENode)
{
    for (int NodeNo = 0; NodeNo < RusStr.GetNodesSize(); NodeNo++)
    {
        if (!RusStr.GetNode(NodeNo).IsWordContainer())
            continue;

        const CSemNode& RusNode = RusStr.GetNode(NodeNo);

        // если это Тезаурус
        if (IsThesRoss(RusNode.GetType()))
        {
            long ThesId = GetThesIdByRossId(RusNode.GetType());
            std::string rus_num = GetRoss(RusNode.GetType())->GetEntryStr(RusNode.GetUnitNo());
            long TermId = RusNode.GetInterp()->m_TerminId;

            std::vector<int> CurrentEnglishTermins;
            helper.GetThes(ThesId)->QueryEnglishTranslations(TermId, CurrentEnglishTermins);
            long count = CurrentEnglishTermins.size();
            if (count > 0)
            {
                long num = CurrentEnglishTermins[0];
                const CInnerTermin& TermPtr = helper.GetThes(ThesId)->m_Termins[num];
                std::string eng_num = Format("%i", TermPtr.m_TerminId);

                CEngInterp interp;
                interp.m_DictType = RusNode.GetType();
                interp.m_UnitNo = GetRoss(RusNode.GetType())->LocateUnit(eng_num.c_str(), 1);
                interp.m_TerminId = TermPtr.m_TerminId;
                interp.m_ThesaurusId = ThesId;

                if (interp.m_UnitNo != ErrUnitNo)
                {
                    std::vector<CEngInterp> mapRes;
                    mapRes.push_back(interp);
                    mapRNodeToENode[NodeNo] = mapRes;
                }
                else
                {
                    InterpretWithPlugArticles(NodeNo, mapRNodeToENode);
                    //  if InterpretWithPlugArticles was successful
                    if (mapRNodeToENode.find(NodeNo) != mapRNodeToENode.end())
                    {
                        std::vector<CEngInterp>& mapRes = mapRNodeToENode[NodeNo];
                        for (auto& mapRe : mapRes)
                        {
                            mapRe.m_TerminId = interp.m_TerminId;
                            mapRe.m_ThesaurusId = interp.m_ThesaurusId;
                        }
                    };
                }
                continue;
            }
        }

        // берем англ. эквиваленты из русской статьи
        std::vector<SEngEquiv> vectorEngEquivs;
        GetEngEquivsFromRusArticle(vectorEngEquivs, RusNode.GetUnitNo(), RusNode.GetType(), NodeNo);

        // устанавливаем соотвествие русских словарей английским
        std::vector<DictTypeEnum> EngDictTypes;
        if (RusNode.GetType() == OborRoss)
        {
            EngDictTypes.push_back(Aoss);
            EngDictTypes.push_back(EngObor);
            EngDictTypes.push_back(EngCollocRoss);
        }
        else if (RusNode.GetType() == CollocRoss)
        {
            EngDictTypes.push_back(EngCollocRoss);
            for (const auto& vectorEngEquiv : vectorEngEquivs)
            {
                if (vectorEngEquiv.m_StrEngWord.find("_") == std::string::npos)
                {
                    EngDictTypes.push_back(Aoss);
                    break;
                }
            }
        }
        else
        {
            EngDictTypes.push_back(Aoss);
            for (const auto& vectorEngEquiv : vectorEngEquivs)
            {
                if (vectorEngEquiv.m_StrEngWord.find("_") != std::string::npos)
                {
                    EngDictTypes.push_back(EngCollocRoss);
                    EngDictTypes.push_back(EngObor);
                    break;
                }
            }
        }

        // ищем в английиских словарях те англ. эквиваленты, к-рые указаны в поле ENG
        GetEngEquivsFromVector(mapRNodeToENode, NodeNo, vectorEngEquivs, EngDictTypes);

        CEnglishEquivMap::iterator it = mapRNodeToENode.find(NodeNo);
        // в англйиских словарях удалось найти словарные статьи, указанные в поле ENG
        if (it != mapRNodeToENode.end())
            continue;

        // в крайнем случае интерпретируем заглушкой
        InterpretWithPlugArticles(NodeNo, mapRNodeToENode);
    }

    FindEquivForLexFunct(mapRNodeToENode);
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::FindEquivForLexFunct(CEnglishEquivMap& mapRNodeToENode)
{
    for (const auto& lexFunct : RusStr.GetLexFuncts())
    {
        const CLexFunctRel& lexFun = lexFunct;
        CEnglishEquivMap::iterator SitEquivs = mapRNodeToENode.find(lexFun.m_SourceNodeNo);
        if (SitEquivs == mapRNodeToENode.end())
            continue;

        std::vector<CEngInterp> newSitEquivs;
        std::vector<CEngInterp> newParamEquivs;
        CLexicalFunctionField LexicalFunct("", "");
        CRossInterp prep;
        CLexFunctRel LexFunctRel;
        for (const auto& second_item : SitEquivs->second)
        {
            if (HasThisLexFunc(lexFun.m_LexFunctName, second_item, LexicalFunct))
            {
                MakeLower(LexicalFunct.m_Lemma);
                long ParamUnitNo = GetRoss(Aoss)->LocateUnit(LexicalFunct.m_Lemma.c_str(), LexicalFunct.m_MeanNum);
                if (ParamUnitNo != ErrUnitNo)
                {
                    newSitEquivs.push_back(second_item);
                    CEngInterp newInterp;
                    newInterp.m_UnitNo = ParamUnitNo;
                    newInterp.m_DictType = Aoss;
                    newParamEquivs.push_back(newInterp);
                    prep = LexicalFunct.m_Prep;
                    break;
                }
                else
                {
                    if (IsParameterOfAdjOrAdv(lexFun.m_LexFunctName))
                    {
                        newSitEquivs.push_back(second_item);
                        LexFunctRel.m_LexFunParamLemma = LexicalFunct.m_Lemma;
                    }
                }
            }
        }

        //assert(newValEquivs.size() == newSitEquivs.size() );
        if (newSitEquivs.size())
        {
            LexFunctRel.m_SourceNodeNo = lexFun.m_SourceNodeNo;
            LexFunctRel.m_TargetNodeNo = lexFun.m_TargetNodeNo;
            LexFunctRel.m_LexFunctName = lexFun.m_LexFunctName;
            LexFunctRel.m_Prep.m_UnitNo = prep.m_UnitNo;
            LexFunctRel.m_Prep.m_DictType = prep.m_DictType;
            m_LexFuncts.push_back(LexFunctRel);

            mapRNodeToENode[lexFun.m_SourceNodeNo] = newSitEquivs;
            if (newParamEquivs.size())
                mapRNodeToENode[lexFun.m_TargetNodeNo] = newParamEquivs;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::FindEngEquivForRusArticle(CEngInterp rusUnit, std::vector<CEngInterp>& vectorEngEquivsFromDict,
                                                 DictTypeEnum EngDictType)
{
    std::vector<SEngEquiv> vectorEngEquivs;
    GetEngEquivsFromRusArticle(vectorEngEquivs, rusUnit.m_UnitNo, rusUnit.m_DictType);
    std::vector<DictTypeEnum> dicts;
    dicts.push_back(EngDictType);
    FindEngWords(vectorEngEquivsFromDict, vectorEngEquivs, dicts);
    if (!vectorEngEquivsFromDict.size())
    {
        std::string RusWord = GetRoss(rusUnit.m_DictType)->GetEntryStr(rusUnit.m_UnitNo);
        FindEnglishEquiv(vectorEngEquivsFromDict, RusWord,
                         GetRoss(rusUnit.m_DictType)->GetUnitMeanNum(rusUnit.m_UnitNo), EngDictType);
        IntersectEngEquivs(vectorEngEquivs, vectorEngEquivsFromDict);
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::IntersectEngEquivs(std::vector<SEngEquiv>& vectorEngEquivsFromRusArticle,
                                          std::vector<CEngInterp>& vectorEngEquivsFromAoss)
{
    if (vectorEngEquivsFromRusArticle.size() == 0)
        return;

    std::vector<long> delEquivsNum;
    for (int i = 0; i < vectorEngEquivsFromAoss.size(); i++)
    {
        CRossInterp& UnitInterp = vectorEngEquivsFromAoss[i];
        std::string strEngWord = GetRoss(UnitInterp.m_DictType)->GetEntryStr(UnitInterp.m_UnitNo);
        int meanNo = GetRoss(UnitInterp.m_DictType)->GetUnitMeanNum(UnitInterp.m_UnitNo);
        int j = 0;
        for (; j < vectorEngEquivsFromRusArticle.size(); j++)
        {
            if (strEngWord == vectorEngEquivsFromRusArticle[j].m_StrEngWord)
            {
                if (vectorEngEquivsFromRusArticle[j].m_iMeanNum != 10)
                {
                    if (vectorEngEquivsFromRusArticle[j].m_iMeanNum == meanNo)
                        break;
                }
                else
                    break;
            }
        }
        if (j == vectorEngEquivsFromRusArticle.size())
            delEquivsNum.push_back(i);
    }

    if (delEquivsNum.size() != vectorEngEquivsFromAoss.size())
        for (int i = delEquivsNum.size() - 1; i >= 0; i--)
            vectorEngEquivsFromAoss.erase(vectorEngEquivsFromAoss.begin() + delEquivsNum[i]);
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::GetAFieldVector(std::string FieldStr, DictTypeEnum type, std::vector<TCortege>& vectorAgx,
                                       long UnitNo) const
{
    if (type == NoneRoss)
        return;
    if (UnitNo != ErrUnitNo)
        if (!GetRoss(type)->IsEmptyArticle(UnitNo))
            for (int i = GetRoss(type)->GetUnitStartPos(UnitNo); i <= GetRoss(type)->GetUnitLastPos(UnitNo); i++)
            {
                long FieldNo = GetRoss(type)->GetCortegeFieldNo(i);
                if (FieldStr == GetRoss(type)->Fields[FieldNo].FieldStr)
                    vectorAgx.push_back(GetRossHolder(type)->GetCortegeCopy(i));
            }
}

/////////////////////////////////////////////////////////////////////////////
// эта функция берет все эквиваленты из поля ENG
//  если есть ENUMBER рабртает ТОЛЬКО по нему
//  пробует EDOMAIN (пока пустая, т.к. RusStr.GetClausePO() все равно не работает)
//  пробует ELEX
//  пробует EOPERATOR
//  пробует EPREP
//  пробует ELF
//  затем смотрит на EGF и ESF

void CEngSemStructure::GetEngEquivsFromRusArticle(std::vector<SEngEquiv>& vectorEngEquivs, int RusUnitNo,
                                                  DictTypeEnum DictType /* = Ross*/, int iRusNode /* = -1*/) const
{
    if (RusUnitNo == ErrUnitNo)
        return;
    if (DictType == NoneRoss)
        return;
    //
    std::vector<TCortege> corteges;
    GetRossHolder(DictType)->GetFieldValues(std::string("ENG"), RusUnitNo, corteges);

    for (const auto& c : corteges)
    {
        SEngEquiv engEquiv;
        if (c.is_null(0))
            continue;
        std::string strEngWord = GetRoss(DictType)->GetDomItemStr(c.GetItem(0));
        //
        int pos = strEngWord.find("#delete_numeral_prefix");
        if (pos != std::string::npos)
        {
            engEquiv.m_StrNumeral = strEngWord.substr(pos);
            strEngWord.erase(pos);
        }
        pos = strEngWord.find("#ed");
        if (pos != std::string::npos && pos > 0)
        {
            engEquiv.m_StrNumeral = strEngWord.substr(pos);
            strEngWord.erase(pos);
        }
        //
        engEquiv.m_StrEngWord = strEngWord;

        if (!c.is_null(1))
        {
            std::string meanNum = GetRoss(DictType)->GetDomItemStr(c.GetItem(1));
            engEquiv.m_iMeanNum = meanNum[0] - '0';
        }

        if (!c.is_null(2))
            engEquiv.m_StrLexFunc = GetRoss(DictType)->GetDomItemStr(c.GetItem(2));
        else
            engEquiv.m_StrLexFunc = "";

        if (DictType == Ross)
            engEquiv.m_RusPoses = RusStr.GetPosesFromRusArticle(*GetRossHolder(DictType), RusUnitNo);
        vectorEngEquivs.push_back(engEquiv); // здесь поля ENG
    }
    //
    if (iRusNode == -1)
        return;
    const CSemNode& rusNode = RusStr.GetNode(iRusNode);
    if (rusNode.m_MainWordNo == -1)
        return;
    const CSemWord& rusWord = rusNode.GetWord(rusNode.m_MainWordNo);

    std::vector<SEngEquiv> tempEngEquivs;

    // обработка ENUMBER
    std::vector<TCortege> vectorAnm;
    GetAFieldVector("ENUMBER", DictType, vectorAnm, RusUnitNo);

    std::vector<long> vecListByAnm;
    for (auto& c : vectorAnm)
    {
        if (c.is_null(0))
            continue;
        long theId = c.m_BracketLeafId - 1;
        vecListByAnm.push_back(theId);

        int i1 = atoi(rusWord.m_NumeralPrefix.c_str());
        std::string strANM = GetCortegeStr(rusNode.GetType(), c);
        int i2 = atoi(strANM.c_str());
        if (i1 != i2)
            continue;

        if (theId < vectorEngEquivs.size())
        {
            tempEngEquivs.push_back(vectorEngEquivs[theId]);
            vectorEngEquivs = tempEngEquivs;
            return;
        }
    }

    // берем те эквиваленты, на которые не ссылается никакое ENUMBER
    if (!vecListByAnm.empty())
    {
        for (int i = 0; i < vectorEngEquivs.size(); i++)
        {
            if (find(vecListByAnm.begin(), vecListByAnm.end(), i) != vecListByAnm.end())
                continue;
            tempEngEquivs.push_back(vectorEngEquivs[i]);
        }
    }
    if (tempEngEquivs.size() > 0)
    {
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // обработка EDOMAIN
    std::vector<TCortege> vectorApo;
    GetAFieldVector("EDOMAIN", DictType, vectorApo, RusUnitNo);
    long ClauseNo = RusStr.GetNode(iRusNode).m_ClauseNo;
    std::string tema = RusStr.GetClausePO(ClauseNo);

    // возьмем все связи (но дополнительные отношения брать не будем!)
    std::vector<long> inRelsRus;
    RusStr.GetIncomingRelations(iRusNode, inRelsRus, false);
    std::vector<long> outRelsRus;
    RusStr.GetOutcomingRelations(iRusNode, outRelsRus);
    std::vector<long> usingRels;
    for (const auto& inRelsRu : inRelsRus)
    {
        const CSemRelation* R = RusStr.GetRelation(inRelsRu);
        if (R->m_bReverseRel && !R->m_bDopRelation)
            usingRels.push_back(inRelsRu);
    }
    for (const auto& outRelsRu : outRelsRus)
    {
        const CSemRelation* R = RusStr.GetRelation(outRelsRu);
        if (!R->m_bReverseRel && !R->m_bDopRelation)
            usingRels.push_back(outRelsRu);
    }

    // !!! если это место раскомментировать, "она" перейдет в "she", а не в "it"
    //	if( usingRels.size()==0 )
    //		return;
    //

    // обработка ELEX
    std::vector<TCortege> vectorAlx;
    GetAFieldVector("ELEX", DictType, vectorAlx, RusUnitNo);

    std::vector<long> vecGoodByAlx;
    for (const auto& vectorAlx_item : vectorAlx)
    {
        if (vectorAlx_item.is_null(0))
            continue;
        long theId = vectorAlx_item.m_BracketLeafId - 1;

        if (vectorAlx_item.m_LeafId == 0) //если это ELEX без индекса
        {
            // не может быть ELEX без индекса
            assert(false);
        }

        std::string strALX = GetCortegeStr(rusNode.GetType(), vectorAlx_item);
        MakeUpper(strALX);

        for (const auto& usingRel : usingRels)
        {
            if (RusStr.GetRelation(usingRel)->m_Valency.m_LeafId != vectorAlx_item.m_LeafId)
                continue;

            int iRusActant;
            if (RusStr.GetRelation(usingRel)->m_bReverseRel)
                iRusActant = RusStr.GetRelation(usingRel)->m_SourceNodeNo;
            else
                iRusActant = RusStr.GetRelation(usingRel)->m_TargetNodeNo;

            const CSemNode& rusNode = RusStr.GetNode(iRusActant);
            int iSemMainWord = rusNode.m_MainWordNo;
            if (iSemMainWord == -1)
                continue;
            std::string strVAL = rusNode.GetWord(iSemMainWord).m_Lemma;

            // если это указание вышестоящего концепта
            if (strALX[0] == '#')
            {
                if (!_find(rusNode.m_HigherConcepts, strALX))
                    continue;
            }
            else if (strVAL != strALX)
            {
                // проверяем еще эквиваленты слова
                long j = 0;
                for (; j < rusNode.GetWord(iSemMainWord).m_WordEquals.size(); j++)
                {
                    std::string strAspVerb = rusNode.GetWord(iSemMainWord).m_WordEquals[j];
                    if (strAspVerb == strALX)
                        break;
                }
                /*
			  если и в аспектных парах нет, тогда попробуем найти
			  с помощью анафорических связей
			  */
                if (j == rusNode.GetWord(iSemMainWord).m_WordEquals.size())
                {
                    long nd = RusStr.GetAnaphoraTarget(iRusActant);
                    if ((nd == -1) || !RusStr.GetNode(nd).IsLemma(strALX))
                        continue;
                };
            };

            if (theId < vectorEngEquivs.size())
                vecGoodByAlx.push_back(theId);
        }
    } // vectorAlx.size()

    if (vecGoodByAlx.size() > 0)
    {
        for (const auto& vecGoodByAlx_item : vecGoodByAlx)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAlx_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // обработка EOPERATOR
    std::vector<TCortege> vectorAop;
    GetAFieldVector("EOPERATOR", DictType, vectorAop, RusUnitNo);

    std::vector<long> vecGoodByAop;
    for (const auto& vectorAop_item : vectorAop)
    {
        if (vectorAop_item.is_null(0))
            continue;
        long theId = vectorAop_item.m_BracketLeafId - 1;

        std::string strAOP = GetCortegeStr(rusNode.GetType(), vectorAop_item);
        if (vectorAop_item.m_LeafId == 0) //если это EOPERATOR без индекса
        {
            if (strAOP == "БЫ")
            {
                if (!RusStr.GetSemClause(rusNode.m_ClauseNo).m_HasParticleBY)
                    continue;
            }
            else
            {
                if (!rusNode.HasRelOperator(strAOP))
                    continue;
            }
            if (theId < vectorEngEquivs.size())
                vecGoodByAop.push_back(theId);
        }

        for (const auto& usingRel : usingRels)
        {
            if (RusStr.GetRelation(usingRel)->m_Valency.m_LeafId != vectorAop_item.m_LeafId)
                continue;

            int iRusActant;
            if (RusStr.GetRelation(usingRel)->m_bReverseRel)
                iRusActant = RusStr.GetRelation(usingRel)->m_SourceNodeNo;
            else
                iRusActant = RusStr.GetRelation(usingRel)->m_TargetNodeNo;

            const CSemNode& rusNode = RusStr.GetNode(iRusActant);
            if (!RusStr.GetNode(iRusActant).HasRelOperator(strAOP))
                continue;
            if (theId < vectorEngEquivs.size())
                vecGoodByAop.push_back(theId);
        }
    }

    if (!vecGoodByAop.empty())
    {
        for (const auto& vecGoodByAop_item : vecGoodByAop)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAop_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // обработка EPREP
    std::vector<TCortege> vectorAPredlog;
    GetAFieldVector("EPREP", DictType, vectorAPredlog, RusUnitNo);

    std::vector<long> vecGoodByAPredlog;
    for (const auto& vectorAPredlog_item : vectorAPredlog)
    {
        if (vectorAPredlog_item.is_null(0))
            continue;
        if (vectorAPredlog_item.m_LeafId != 0)
            continue; //EPREP должен быть без индекса
        long theId = vectorAPredlog_item.m_BracketLeafId - 1;
        if (theId >= vectorEngEquivs.size())
            continue;
        std::string strAOP = GetCortegeStr(rusNode.GetType(), vectorAPredlog_item);
        uint16_t UnitNo = GetRoss(OborRoss)->LocateUnit(strAOP.c_str(), 1);
        if (!rusNode.HasThePrep(UnitNo))
            continue;
        vecGoodByAPredlog.push_back(theId);
    }

    if (vecGoodByAPredlog.size() > 0)
    {
        for (const auto& vecGoodByAPredlog_item : vecGoodByAPredlog)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAPredlog_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // обработка ELF
    std::vector<TCortege> vectorAlf;
    GetAFieldVector("ELF", DictType, vectorAlf, RusUnitNo);

    std::vector<long> vecGoodByALF;
    for (const auto& vectorAlf_item : vectorAlf)
    {
        if (vectorAlf_item.is_null(0))
            continue;
        if (vectorAlf_item.m_LeafId != 0)
            continue; //ELF должен быть без индекса
        long theId = vectorAlf_item.m_BracketLeafId - 1;
        if (theId >= vectorEngEquivs.size())
            continue;
        std::string strAOP = GetCortegeStr(rusNode.GetType(), vectorAlf_item);
        std::string LF;
        long RelNo = -1;
        if (strAOP.substr(0, 3) == "out")
        {
            LF = strAOP.substr(3);
            Trim(LF);
            RelNo = RusStr.FindLexFunctBySituationNodeNo(iRusNode);
        }
        else if (strAOP.substr(0, 2) == "in")
        {
            std::string op = strAOP.substr(2);
            LF = Trim(op);
            RelNo = RusStr.FindLexFunctByParameterNodeNo(iRusNode);
        }

        if (RelNo == -1)
            continue;
        if (RusStr.GetLexFuncts()[RelNo].m_LexFunctName != LF)
            continue;
        vecGoodByALF.push_back(theId);
    }

    if (vecGoodByALF.size() > 0)
    {
        for (const auto& vecGoodByALF_item : vecGoodByALF)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByALF_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // обработка EGF
    StringVector domens;
    domens.push_back("D_GRAMMEMS");

    std::vector<TCortege> vectorAgx;
    GetAFieldVector("EGF", DictType, vectorAgx, RusUnitNo);

    std::vector<long> vecListByAgx;
    std::vector<long> vecGoodByAgx;
    for (auto& vectorAgx_item : vectorAgx)
    {
        if (vectorAgx_item.is_null(0))
            continue;
        long theId = vectorAgx_item.m_BracketLeafId - 1;
        vecListByAgx.push_back(theId);

        if (vectorAgx_item.m_LeafId == 0) //если это EGF без индекса
        {
            if (!CheckDomensForCortege(domens, vectorAgx_item, DictType))
                continue;

            std::string strGrammems = GetItemStr(vectorAgx_item.GetItem(0), DictType);
            grammems_mask_t Grammems;
            uint32_t Pose;

            m_pData->GetCustomGrammems(strGrammems, Grammems, Pose);

            if (Pose == 0 && Grammems == -1)
                continue;

            if (Pose != 0 && !rusWord.HasPOS(GetPosFromPosBit(Pose)))
                continue;

            if (!(rusWord.GetAllGrammems() & Grammems))
                continue;

            if (theId < vectorEngEquivs.size())
            {
                vecGoodByAgx.push_back(theId);
                vecListByAgx.pop_back();
            }
        }

        else //если это EGFi
        {
            bool bFoundAGX = false;
            std::string strAGX = GetCortegeStr(rusNode.GetType(), vectorAgx_item);

            for (auto& usingRel : usingRels)
            {
                if (RusStr.GetRelation(usingRel)->m_Valency.m_IsAddition)
                    continue;
                if (RusStr.GetRelation(usingRel)->m_Valency.m_LeafId != vectorAgx_item.m_LeafId)
                    continue;

                bFoundAGX = true;

                int iRusActant;
                if (RusStr.GetRelation(usingRel)->m_bReverseRel)
                    iRusActant = RusStr.GetRelation(usingRel)->m_SourceNodeNo;
                else
                    iRusActant = RusStr.GetRelation(usingRel)->m_TargetNodeNo;

                if (CheckDomensForCortege(domens, vectorAgx_item, DictType))
                {
                    //если это не формат, взятый из GF а просто часть речи и граммемы
                    int semMainWord = RusStr.GetNode(iRusActant).m_MainWordNo;
                    if (semMainWord == -1)
                        continue;

                    std::string strGrammems = GetItemStr(vectorAgx_item.GetItem(0), DictType);
                    part_of_speech_mask_t Pose;
                    grammems_mask_t Grammems;
                    m_pData->GetCustomGrammems(strGrammems, Grammems, Pose);
                    if (Pose == 0 && Grammems == -1)
                        continue;
                    if (Pose != 0 && !RusStr.GetNode(iRusActant).GetWord(semMainWord).HasPOS(GetPosFromPosBit(Pose)))
                        continue;
                    if (!(RusStr.GetNode(iRusActant).GetWord(semMainWord).GetAllGrammems() & Grammems))
                        continue;

                    if (theId < vectorEngEquivs.size())
                    {
                        vecGoodByAgx.push_back(theId);
                        vecListByAgx.pop_back();
                    }
                }
                else
                {
                    std::string dbg_str = GetItemStr(vectorAgx_item.GetItem(0), DictType);

                    //проверяем на эквивалентность с тем кортежем, по которому Леша собрал

                    const CSemRelation& rusRel = *RusStr.GetRelation(usingRel);
                    if (!CompareCortegeItems(GetRossHolder(DictType), vectorAgx_item, rusRel.m_SynReal.m_Cortege) &&
                        (strAGX != "+"))
                        continue;
                    if (theId < vectorEngEquivs.size())
                    {
                        vecGoodByAgx.push_back(theId);
                        vecListByAgx.pop_back();
                    }
                }
            }

            if (!bFoundAGX && strAGX == "-")
            {
                if (theId < vectorEngEquivs.size())
                {
                    vecGoodByAgx.push_back(theId);
                    vecListByAgx.pop_back();
                }
            }
        }
    } // vectorAgx.size()

    // обработка ESF
    std::vector<TCortege> vectorAcx;
    GetAFieldVector("ESF", DictType, vectorAcx, RusUnitNo);

    std::vector<long> vecListByAcx;
    std::vector<long> vecGoodByAcx;
    for (const auto& vectorAcx_item : vectorAcx)
    {
        if (vectorAcx_item.is_null(0))
            continue;
        long theId = vectorAcx_item.m_BracketLeafId - 1;
        vecListByAcx.push_back(theId);

        if (vectorAcx_item.m_LeafId == 0) // если это АCХ без индекса
        {
            std::string strACX = GetCortegeStr(rusNode.GetType(), vectorAcx_item);

            std::vector<std::string> SemFets;
            SemFets.push_back(strACX.c_str());
            IncludeLowerInHierarchy(&m_pData->m_HierarchySemFetDoc, SemFets);
            int k = 0;
            for (; k < SemFets.size(); k++)
            {
                if (HasSemFetPro(RusStr.GetNode(iRusNode), SemFets[k]))
                    break;
            }
            if (k >= SemFets.size())
                continue;

            if (theId < vectorEngEquivs.size())
            {
                vecGoodByAcx.push_back(theId);
                vecListByAcx.pop_back();
            }
        }

        else //если это АCХi
        {
            bool bFoundACX = false;
            std::string strACX = GetCortegeStr(rusNode.GetType(), vectorAcx_item);

            for (const auto& usingRel : usingRels)
            {
                if (RusStr.GetRelation(usingRel)->m_Valency.m_LeafId != vectorAcx_item.m_LeafId)
                    continue;

                bFoundACX = true;

                int iRusActant;
                if (RusStr.GetRelation(usingRel)->m_bReverseRel)
                    iRusActant = RusStr.GetRelation(usingRel)->m_SourceNodeNo;
                else
                    iRusActant = RusStr.GetRelation(usingRel)->m_TargetNodeNo;

                std::vector<std::string> SemFets;
                SemFets.push_back(strACX.c_str());
                IncludeLowerInHierarchy(&m_pData->m_HierarchySemFetDoc, SemFets);
                int kk = 0;
                for (; kk < SemFets.size(); kk++)
                {
                    if (HasSemFetPro(RusStr.GetNode(iRusActant), SemFets[kk]))
                        break;
                }
                if (kk >= SemFets.size())
                    continue;

                if (theId < vectorEngEquivs.size())
                {
                    vecGoodByAcx.push_back(theId);
                    vecListByAcx.pop_back();
                }
            }
        }
    } // vectorAcx.size()

    // формируем результат
    if (vecGoodByAgx.size() > 0 && vecGoodByAcx.size() > 0)
    {
        for (const auto& vecGoodByAgx_item : vecGoodByAgx)
        {
            if (find(vecGoodByAcx.begin(), vecGoodByAcx.end(), vecGoodByAgx_item) != vecGoodByAcx.end())
                tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAgx_item]);
        }

        if (tempEngEquivs.size() > 0)
        {
            vectorEngEquivs = tempEngEquivs;
            return;
        }
    }

    if (vecGoodByAgx.size() > 0)
    {
        for (const auto& vecGoodByAgx_item : vecGoodByAgx)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAgx_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    if (vecGoodByAcx.size() > 0)
    {
        for (const auto& vecGoodByAcx_item : vecGoodByAcx)
        {
            tempEngEquivs.push_back(vectorEngEquivs[vecGoodByAcx_item]);
        }
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // раз мы здесь, то либо нет ни EGF ни ESF, либо они противоречивы

    // берем те эквиваленты, на которые не ссылается никакая EGF
    if (vecListByAgx.size() > 0)
    {
        for (int i = 0; i < vectorEngEquivs.size(); i++)
        {
            if (find(vecListByAgx.begin(), vecListByAgx.end(), i) != vecListByAgx.end())
                continue;
            tempEngEquivs.push_back(vectorEngEquivs[i]);
        }
    }
    if (tempEngEquivs.size() > 0)
    {
        vectorEngEquivs = tempEngEquivs;
        return;
    }

    // берем те эквиваленты, на которые не ссылается никакая ESF
    if (vecListByAcx.size() > 0)
    {
        for (int i = 0; i < vectorEngEquivs.size(); i++)
        {
            if (find(vecListByAcx.begin(), vecListByAcx.end(), i) != vecListByAcx.end())
                continue;
            tempEngEquivs.push_back(vectorEngEquivs[i]);
        }
    }
    if (tempEngEquivs.size())
    {
        vectorEngEquivs = tempEngEquivs;
        return;
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::FindEngWords(std::vector<CEngInterp>& resEngUnits, std::vector<SEngEquiv>& vectorEngEquivs,
                                    std::vector<DictTypeEnum> EngDictTypes)
{
    for (const auto& engDictType : EngDictTypes)
    {
        for (const auto& vectorEngEquiv : vectorEngEquivs)
        {
            long UnitNo;
            if (vectorEngEquiv.m_iMeanNum == 10)
                UnitNo = GetRoss(engDictType)->LocateUnit(vectorEngEquiv.m_StrEngWord.c_str(), 1);
            else
                UnitNo = GetRoss(engDictType)
                             ->LocateUnit(vectorEngEquiv.m_StrEngWord.c_str(), vectorEngEquiv.m_iMeanNum);
            if (UnitNo != ErrUnitNo)
            {
                if ((vectorEngEquiv.m_RusPoses != -1) && (engDictType == Aoss) &&
                    (vectorEngEquiv.m_iMeanNum == 10))
                {
                    CEngSemWord Dummy;
                    ReadMorphFromMainGF(UnitNo, engDictType, Dummy);
                    part_of_speech_t engPos = GetOnePOS(Dummy.m_Poses);
                    //Gri !!!!!
                    // это место где need переходит в have
                    if (engPos == UnknownPartOfSpeech)
                        continue;
                    if (!((1 << engPos) & (EngPOSesByRusPOS(GetOnePOS(vectorEngEquiv.m_RusPoses), ""))))
                        continue;
                    //gri
                }
                CEngInterp interp;
                interp.m_UnitNo = UnitNo;
                interp.m_DictType = engDictType;
                resEngUnits.push_back(interp);
            }
        }
    }
}

/////////////////////////////////////////////////////////////////////////////

void CEngSemStructure::GetEngEquivsFromVector(CEnglishEquivMap& mapRNodeToENode, int iRusNode,
                                              std::vector<SEngEquiv>& vectorEngEquivs,
                                              std::vector<DictTypeEnum> EngDictTypes)
{
    CEnglishEquivMap::iterator it;
    it = mapRNodeToENode.find(iRusNode);
    if (it != mapRNodeToENode.end())
        FindEngWords(mapRNodeToENode[iRusNode], vectorEngEquivs, EngDictTypes);
    else
    {
        std::vector<CEngInterp> vector_intreps;
        FindEngWords(vector_intreps, vectorEngEquivs, EngDictTypes);
        if (vector_intreps.size())
            mapRNodeToENode[iRusNode] = vector_intreps;
    }
}

/////////////////////////////////////////////////////////////////////////////

bool CEngSemStructure::InterpretWithPlugArticles(long RusNodeNo, CEnglishEquivMap& mapRNodeToENode)
{
    CEngInterp EngEquiv;
    EngEquiv.m_DictType = Aoss;
    EngEquiv.m_UnitNo = ErrUnitNo;
    if (RusStr.GetNode(RusNodeNo).m_SynGroupTypeStr == NAMES_STR)
        return false;
    if (RusStr.GetNode(RusNodeNo).m_SynGroupTypeStr == KEYB_STR)
        return false;

    // числительные
    if (RusStr.GetNode(RusNodeNo).IsPrimitive() &&
        isdigit((unsigned char)RusStr.GetNode(RusNodeNo).GetWord(0).GetWord()[0]) &&
        !RusStr.HasPOS(RusNodeNo, ADV) // "вдвоем"
    )
        return false;

    if (RusStr.IsVerbForm(RusStr.GetNode(RusNodeNo)))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+VERB", 1);
    else if (RusStr.HasPOS(RusNodeNo, NOUN))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+NOUN", 1);
    else if (RusStr.HasPOS(RusNodeNo, ADJ_FULL) || RusStr.HasPOS(RusNodeNo, ADJ_SHORT))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+ADJECTIVE", 1);
    else if (RusStr.HasPOS(RusNodeNo, ADV))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+ADVERB", 1);
    else if (RusStr.HasPOS(RusNodeNo, PRONOUN))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+PRONOUN", 1);
    else if (RusStr.HasPOS(RusNodeNo, PRONOUN_P))
        EngEquiv.m_UnitNo = GetRoss(Aoss)->LocateUnit("+PRON-ADJ", 1);

    if (EngEquiv.m_UnitNo == ErrUnitNo)
        return false;

    std::vector<CEngInterp> vectorEquivs;
    vectorEquivs.push_back(EngEquiv);
    mapRNodeToENode[RusNodeNo] = vectorEquivs;
    return true;
}

/////////////////////////////////////////////////////////////////////////////
