// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Posmorphological Module (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Alexey Sokirko (1999-2002)

#include "MAPostMain.h"
#include <set>
#include "nlp_base/common/utilit.h"
#include "nlp_base/agramtab/RusGramTab.h"

void CMAPost::RunRules()
{
    try
    {
        Rule_HomonymFixList();

        Rule_DeleteRareHomonyms();

        Rule_TwoPredicates();

        Rule_FilterProperName();

        Rule_PredictProperNames();

        Rule_AdverbFromAdjectives();

        Odnobuk();

        if (m_bCanChangeInputText)
        {
            Cifrdef();

            ILeDefLe();
        }

        ParticipleAndVerbInOneForm();

        PronounP_Pronoun_Homonymy();

        if (m_bCanChangeInputText)
        {
            FixedCollocations();
        };

        CorrectOborots();

        SemiAdjectives();

        Rule_Interjections();

        SemiNouns();

        Rule_UZHE();

        Rule_DO();

        Rule_KAK();

        Rule_Ideclinable();

        Rule_DeadPlurals();

        Rule_RelationalAdjective();

        Rule_Fio();

        if (m_bCanChangeInputText)
        {
            Rule_QuoteMarks();
        };

        Rule_ILE();

        if (m_bCanChangeInputText)
        {
            Rule_KAK_MOZHNO();

            Rule_Redublication();

            Rule_CHTO_ZA();

            Rule_VOT_UZHE();
        };

        Rule_UnknownNames();

        Rule_SOROK();

        Rule_ExpandIndeclinableGramcodes();

        Rule_Abbreviation();

        Rule_ChangePatronymicLemmas();

        OtherRules();

        Rule_NeuralTagger();

        Rule_SAM();
    }
    catch (...)
    {
        ErrorMessage("Mapost", "Mapost has crushed!");
        return;
    }
}

void CMAPost::ProcessData(CLemmatizedText& text)
{
    m_Words.clear();
    m_Words.insert(m_Words.end(), text.m_LemWords.begin(), text.m_LemWords.end());

    RunRules();

    text.m_LemWords.clear();
    text.m_LemWords.insert(text.m_LemWords.begin(), m_Words.begin(), m_Words.end());
}

//================================================
//======          ПРАВИЛА     ===================
//================================================

/*
 если после однобуквенного слова в верхнем регистре стоит точка,
 будем считать этот инициалом,  а не союзом.
*/

void CMAPost::Odnobuk()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        // однобуквенное слово,  след.- точка
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_LettersCount != 1)
            continue;
        if (!W.m_bFirstUpperAlpha)
            continue;
        if (W.HasOborot1() != W.HasOborot2())
            continue; // "т.е." - это оборот, его обрабатывать не надо

        const part_of_speech_mask_t poses = (1 << PREP) | (1 << CONJ) | (1 << INTERJ) | (1 << PARTICLE);
        // данное слово может являться  только предлогом, союзом, междометием или частицей
        if (W.GetPoses() & ~poses)
            continue; //?? "по Б.Татарской улице"
        CLineIter next_it = it;
        next_it++;
        if (next_it == m_Words.end())
            continue;
        if (next_it->m_strWord == ".")
        {
            W.DeleteOborotMarks();
            W.DeleteAllHomonyms();
            CHomonym* pH = W.AddNewHomonym();
            pH->SetLemma(W.m_strUpperWord);
            pH->SetPredictedWord(m_DURNOVOGramCode);
        }
    }
}

/*
 1. Если после слова нет знака препинания, тогда это слово не может междометием
 2. Если перед словами "а" и "но" нет знака препиания и эти слов не начинают предложение,
	тогда  они не могут быть союзами,


*/

void CMAPost::Rule_Interjections()
{
    bool bAfterPunctOrSentEnd = true;
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
        if (!it->m_bSpace)
        {
            CLemWord& W = *it;
            if (W.HasDes(ORLE))
            {
                if (W.m_strUpperWord == "А" || W.m_strUpperWord == "НО")
                {
                    if (!bAfterPunctOrSentEnd)
                        W.KillHomonymOfPartOfSpeech(CONJ);
                    else
                        W.KillHomonymOfPartOfSpeech(PARTICLE);
                }

                if (W.HasPos(INTERJ))
                {
                    CLineIter next_it = NextNotSpace(it);
                    if (next_it == m_Words.end() || !next_it->HasDes(OPun))
                        W.KillHomonymOfPartOfSpeech(INTERJ);
                }
            }
            bAfterPunctOrSentEnd = W.HasDes(OPun) || W.HasDes(OSentEnd);
            ;
        };
};

//
/*
  процедура  ищет  последовательность  LLE HYP Х, где Х - это ЛЕ, у которой
  есть омонимы на прилагательное или существительно, если нашлось. тогда LLE и HYP
  ставятся в начало леммы и словоформы Х, а строки  LLE и HYP уничтожаются.
  Работает на примерах:
	 ftp-сервер
	 ftp-серверный
*/
void CMAPost::ILeDefLe()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.m_LettersCount < 3)
            continue;
        if (W.IsInOborot())
            continue;

        int hyp = W.m_strWord.find("-");
        if (hyp == std::string::npos)
            continue;
        // `I-го`, `XX-го` are numerals already (Cifrdef): `го` (the interjection, the particle) is not the ending
        if (W.HasPos(NUMERAL) || W.HasPos(NUMERAL_P))
            continue;
        // первая часть - латиница, второая - русская
        if (!IsEnglishWord(W.m_strWord.substr(0, hyp)))
        {
            continue;
        }

        std::string after_hyp = W.m_strWord.substr(hyp + 1);
        if (!IsRussianWord(after_hyp))
        {
            continue;
        }

        if (W.LemmatizeForm(after_hyp, m_pRusLemmatizer))
            for (int i = 0; i < W.GetHomonymsCount(); i++)
            {
                CHomonym* pH = W.GetHomonym(i);
                pH->SetPredictedWord(pH->GetGramCodes(), pH->m_CommonGramCode);
                auto l = pH->GetLemma();
                pH->SetLemma(l.insert(0, W.m_strUpperWord.substr(0, hyp + 1)));
            }
    }
}

// идем по всем словам
// если найдена словоформа, которой одновременно приписано личная форма глагола
// и причастие, то разделяем эту словоформу на два омонома
// Например, "выдвинут  + ВЫДВИНУТЬ фжцж"
// фж Г св,пе,дст,буд,3л,мн
// цж Г св,пе,прч,прш,стр,ед,мр,кр
// после работы алгоритма получаем
// выдвинут  + ВЫДВИНУТЬ фж
//   выдвинут  + ВЫДВИНУТЬ цж

void CMAPost::ParticipleAndVerbInOneForm()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;

        if (!W.HasPos(PARTICIPLE_SHORT) || !W.HasPos(VERB))
            continue;

        for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
        {
            CHomonym* pH = W.GetHomonym(HomNo);
            const std::string& GramCodes = pH->GetGramCodes();
            std::string VerbGramCodes;
            std::string PartGramCodes;
            if (GramCodes == "??")
                continue;
            for (long i = 0; i < GramCodes.length(); i += 2)
            {
                std::string gram = GramCodes.substr(i, 2);
                BYTE POS = m_pRusGramTab->GetPartOfSpeech(gram.c_str());
                if (POS == PARTICIPLE_SHORT)
                    PartGramCodes += gram;
                else if (POS == VERB)
                    VerbGramCodes += gram;
            };
            if (VerbGramCodes.empty() || PartGramCodes.empty())
                continue;
            pH->SetGramCodes(VerbGramCodes);
            pH->InitAncodePattern();
            CHomonym NewHom = *pH;

            CHomonym* pNewHom = W.AddNewHomonym();
            *pNewHom = NewHom;
            pNewHom->SetGramCodes(PartGramCodes);
            pNewHom->InitAncodePattern();
        }
    };
};

/*
 идем по всем словам, пусть Х - текущая  русская словоформа =/= "это", "то", "их", "его", "ее"
 Пусть Х одновременно приписано два омонима МС-П
 и МС (например, "свое", "каждый"). Проверяем, стоит ли после этой словоформы
 неомонимичное существительное,  причастие, прилагательное, или местоим. прил, согласованное с этим по роду числу и падежу.
 Если стоит, тогда удаляем омоноим МС.
 Например,
   +свои люди
   +всякий  человек
   -если я найду, то облако взлетит.
   -Это облако.
   -я считал его/ее великим учителем
   -я считал их идиотами.
*/
void CMAPost::PronounP_Pronoun_Homonymy()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasPos(PRONOUN_P) || !W.HasPos(PRONOUN))
            continue;

        if ((W.m_strUpperWord == "ЭТО") || (W.m_strUpperWord == "ТО") || (W.m_strUpperWord == "ИХ") ||
            (W.m_strUpperWord == "ЕГО") || (W.m_strUpperWord == "ЕЕ") || (W.m_strUpperWord == "ЕЁ"))
            continue;

        int HomNo = W.GetHomonymByPOS(PRONOUN_P);
        if (HomNo == -1)
            continue;

        CLineIter next_it = NextNotSpace(it);
        if (next_it == m_Words.end())
            continue;
        if (next_it->GetHomonymsCount() == 0)
            continue;

        bool bAgreed = true;
        for (int i = 0; i < next_it->GetHomonymsCount(); i++)
        {
            const CHomonym* pNoun = next_it->GetHomonym(i);
            bAgreed = bAgreed && m_pRusGramTab->GleicheGenderNumberCase(pNoun->m_CommonGramCode.c_str(),
                                                                        pNoun->GetGramCodes().c_str(),
                                                                        W.GetHomonym(HomNo)->GetGramCodes().c_str());
        }
        if (bAgreed)
            W.KillHomonymOfPartOfSpeech(PRONOUN);
    };
};

// выдает по форме и части речи парадигму
bool CMAPost::HasParadigmOfFormAndPoses(std::string WordForm, part_of_speech_mask_t Poses) const
{
    std::vector<CFormInfo> Paradigms;
    m_pRusLemmatizer->CreateParadigmCollection(false, WordForm, false, false, Paradigms);

    for (auto& p : Paradigms)
    {
        std::string AnCode = p.GetSrcAncode();
        part_of_speech_t POS = m_pRusGramTab->GetPartOfSpeech(AnCode.c_str());
        grammems_mask_t Grams;
        m_pRusGramTab->GetGrammems(AnCode.c_str(), Grams);
        if (Poses & (1 << POS))
            return true;
    };

    return false;
}

/*
 функция ищет словосочетания по леммам, если нашла удаляет все строки, кроме главного слова
 в  главном слове лемму заменяет на интерфейсную строку CFixedColloc::m_InterfaceString
 например, оборот "кто бы то ни был" заменится на "кто?"
*/
void CMAPost::FixedCollocations()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it = NextNotSpace(it))
    {
        for (long CollocNo = 0; CollocNo < m_FixedCollocs.size(); CollocNo++)
        {
            CLineIter main_it = m_Words.end();
            CHomonym* main_hom = 0;
            bool HasEndSent = false;
            long ItemNo = 0;
            const CFixedColloc& C = m_FixedCollocs[CollocNo];
            int OpenOborots = 0;
            ;
            CLineIter curr_it = it;
            for (; ItemNo < C.m_Lemmas.size() && curr_it != m_Words.end(); ItemNo++, curr_it = NextNotSpace(curr_it))
            {
                CLemWord& W = *curr_it;
                /*
					Если найденное словосочетание пересекается с оборотом, но не включает его, и оборот не включает данное
					словосочетание(например,"что за счет его" оборот "за счет"), тогда  не будем строить это
				*/
                if (W.HasOborot1())
                    OpenOborots++;
                if (W.HasOborot2())
                    OpenOborots--;
                HasEndSent |= W.HasDes(OSentEnd);

                int i = 0;
                for (; i < W.GetHomonymsCount(); i++)
                {
                    const CHomonym* pH = W.GetHomonym(i);

                    if ((pH->GetLemma() == C.m_Lemmas[ItemNo].m_Lemma)        // проверим лемму
                        && ((C.m_Lemmas[ItemNo].m_POS == UnknownPartOfSpeech) // проверим часть речи
                            || pH->HasPos(C.m_Lemmas[ItemNo].m_POS)))
                    {
                        W.SetAllOtherHomsDel(i); // помечаем  найденный омоним
                        break;
                    }
                }

                if (i == W.GetHomonymsCount())
                    break; // эта лемма не совпала

                // сохраняем главную строку словосочетания, чтобы потом ее не удалять
                if (ItemNo == C.m_MainWordNo)
                    main_it = curr_it;
            };

            if (OpenOborots == 0)
                if (ItemNo == C.m_Lemmas.size())
                {
                    // нашли словосочетание.
                    // it  указывает на первое слово словосочетания
                    // curr_it указывает на первое слово, которое уже не входит в словосочетание

                    if (HasEndSent)
                        main_it->AddDes(OSentEnd);

                    main_it->SafeDeleteMarkedHomonyms();
                    assert(main_it->GetHomonymsCount() == 1);
                    // меняем лемму в главное строке
                    main_it->GetHomonym(0)->SetLemma(C.m_InterfaceString);
                    m_Words.erase(it, main_it);
                    it = main_it;
                    it++;
                    m_Words.erase(it, curr_it);
                    // выходим из цикла по словосочетаниям, поскольку нашли хотя бы одно словосочетание
                    it = main_it;
                    break;
                };
        }; // цикл по словосочетаниям
    }
};

void CMAPost::OtherRules()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        CLineIter next_it = it;
        CLineIter prev_it = it;
        next_it++;
        if (it != m_Words.begin())
        {
            // рассказ о ели  (удаляем омоним "есть" после предлога)
            // only if the word keeps a non-verb homonym: `из заинтересовало` (a verb after a preposition, a broken
            // text of the corpus) lost all its homonyms and the output asserted
            prev_it--;
            if (W.HasPos(VERB) && W.GetHomonymsCount() > 0 && (*prev_it).GetHomonymsCount() == 1 &&
                (*prev_it).HasPos(PREP))
            {
                bool keeps = false;
                for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
                {
                    CHomonym* pH = W.GetHomonym(HomNo);
                    pH->m_bDelete = pH->HasPos(VERB);
                    keeps = keeps || !pH->m_bDelete;
                }
                if (keeps)
                    W.SafeDeleteMarkedHomonyms();
                else
                    for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
                        W.GetHomonym(HomNo)->m_bDelete = false;
            }
        }
        if (W.HasDes(ONumChar) && W.GetPoses() == 0)
        {
            W.DeleteAllHomonyms();
            CHomonym* pNew = W.AddNewHomonym();
            pNew->SetPredictedWord(m_pRusGramTab->GetAllGramCodes(NOUN, rAllCases | rAllNumbers | rAllGenders, 0),
                                   m_pRusGramTab->GramCodes().m_InanimIndeclNoun);
            pNew->SetLemma(W.m_strUpperWord);
            W.AddDes(ContainsRussianLetter(W.m_strWord) ? ORLE : OLLE);
        }
    };
}

/*
 удаляем пометы EXPR1 и EXPR=TITLE_SENSE из графемат. помет, если для него  не было найдено
  EXPR2 через 20 слов
 */

void CMAPost::CorrectOborots()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.HasOborot1())
        {
            int Count = 0;
            for (CLineIter next_it = it; next_it != m_Words.end(); next_it++)
            {
                if ((Count > 20) || (next_it->HasOborot1() && it != next_it))
                {
                    W.DeleteOborotMarks();
                    break;
                }
                if (next_it->HasOborot2())
                    break;
                Count++;
            }
        }
    }
};

/*
 Правило проходит по всем словам, которые не были найдены в морфологии.
 Смотрит, не начинаются ли они с префикса "полу-",  если начинаются, и в морфологии есть
 такое же прилагательное  без приставки, тогда ставим лемму без приставки, а в графем.
 пометы заносим  графету "#ПОЛУ"
*/

void CMAPost::SemiAdjectives()
{
    std::string prefix = "ПОЛУ";
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!W.IsPredicted())
            continue;
        if (!startswith(W.m_strUpperWord, prefix))
            continue;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            auto l = W.GetHomonym(i)->GetLemma();
            l.erase(0, prefix.length());
            W.GetHomonym(i)->SetLemma(l);
        }
        // установка графематической пометы
        W.m_UnparsedGraphemDescriptorsStr += " #ПОЛУ ";
    };
};

/*
 Правило проходит по всем словам, которые не были найдены в морфологии.
 Смотрит, не начинаются ли они с префикса "пол-" ("полу-"),  если начинаются, и в морфологии есть
 такое же существительное  без приставки, тогда ставим лемму без приставки, а в графем.
 пометы заносим  графету "#ПОЛУ".
 Если слово без приставки стоит в родительном падеже, тогда нужно выставить
 граммем им., вн. и  рд.
 Например,
  Полчаса оказались (им)
  Я прождал полчаса (вн)
  Мечта этого получаса (вн) ??
 Во всех остальных случаях нужно оставить граммемы без изм.
   получасом раньше
*/

/*
  "первые полчаса речи были образцом ораторского мастерства"
  "Прошло полчаса"
   Считаем,	 что все сущесвительные начинающиеся с "пол-" имеют граммему множественного
   числа, чтобы собралась группа "первые полчаса" . Поэтому примеры:
   "Прошло полчаса"
   "Пол-Москвы знает об этом"
   будут не собираться на синтаксисе, но соберутся на семантике,
   где несогласование по роду не является фатальным.
*/

void CMAPost::SemiNouns()
{
    std::vector<std::string> prefixes = {"ПОЛУ", "ПОЛ-", "ПОЛ"};
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!W.IsPredicted())
            continue;

        size_t PrefixLen = 0;
        bool bChangeToPlural = false;
        {
            for (size_t i = 0; i < prefixes.size(); ++i)
            {
                if (startswith(W.m_strUpperWord, prefixes[i]))
                {
                    PrefixLen = prefixes[i].length();
                    if (prefixes[i] != "ПОЛУ")
                    {
                        bChangeToPlural = true;
                    }
                    break;
                }
            }
            if (PrefixLen == 0)
                continue;
        }

        BYTE POS = NOUN;
        {
            std::string WordForm = it->m_strUpperWord;
            WordForm.erase(0, PrefixLen);
            if (WordForm.length() <= 6)
                continue;
            if (!HasParadigmOfFormAndPoses(WordForm, 1 << POS))
            {
                POS = NUMERAL;
                if (!HasParadigmOfFormAndPoses(WordForm, 1 << POS))
                    continue; //полмиллиона
            };
        }

        // установка графематической пометы
        W.m_UnparsedGraphemDescriptorsStr += " #ПОЛУ ";

        // установка граммем
        if (bChangeToPlural)
            for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
            {
                CHomonym* pH = W.GetHomonym(HomNo);
                uint64_t Grammems;
                std::string GramCodes;

                bool SingularGenitivFound = false;
                // the word without the prefix may have the plural itself ("Москвы" is also nom. pl.), add a code once
                auto add_code = [&GramCodes](const std::string& code) {
                    for (size_t k = 0; k + 1 < GramCodes.length(); k += 2)
                        if (GramCodes.compare(k, 2, code) == 0)
                            return;
                    GramCodes += code;
                };
                for (int i = 0; i < pH->GetGramCodes().length(); i += 2)
                    if (pH->GetGramCodes()[i] != '?')
                    {
                        m_pRusGramTab->GetGrammems((pH->GetGramCodes().c_str() + i), Grammems);
                        if (Grammems & _QM(rSingular))
                        {
                            // конвертируем во множественное число
                            Grammems &= (~_QM(rSingular));
                            Grammems |= _QM(rPlural);

                            std::string NewGramCode;
                            if (m_pRusGramTab->GetGramCodeByGrammemsAndPartofSpeechIfCan(POS, Grammems, NewGramCode))
                                add_code(NewGramCode);

                            if (Grammems & _QM(rGenitiv))
                            {
                                uint64_t Gram = Grammems & ~_QM(rGenitiv);
                                // добавляем винительный  и именительный мн. числа, если нашли родительный
                                if (m_pRusGramTab->GetGramCodeByGrammemsAndPartofSpeechIfCan(
                                        POS, Gram | _QM(rNominativ), NewGramCode))
                                    add_code(NewGramCode);

                                if (m_pRusGramTab->GetGramCodeByGrammemsAndPartofSpeechIfCan(
                                        POS, Gram | _QM(rAccusativ), NewGramCode))
                                    add_code(NewGramCode);
                            }
                        }
                        else
                            add_code(pH->GetGramCodes().substr(i, 2));
                    };

                if (!GramCodes.empty())
                {
                    pH->SetGramCodes(GramCodes);
                    pH->InitAncodePattern();
                }
            }
    }
};

/*
  правило идет  по файлу и ищет словоформу УЖЕ. Если после него нет запятой или слова
  с родительным падежом, тогда из этой словоформы удаляется омоним прилагательного
  сравнительной степени
  Например:
   + сказка о белом уже
   + уже ушел
   - Эта кровать уже, чем диван.
   - Эта кровать уже дивана.
*/
void CMAPost::Rule_UZHE()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "УЖЕ")
            continue;

        CLineIter next_it = NextNotSpace(it);

        if ((next_it != m_Words.end()) && !next_it->m_bComma && (next_it->GetHomonymByGrammem(rGenitiv) == -1))
        {
            W.KillHomonymOfPartOfSpeech(ADJ_FULL);
        }
    };
};

/*
	"самого", "самому", "самом" are forms of САМ and of САМЫЙ. If both are left (no neural tagger or it is not sure,
	so the rule goes after it) and the next word is a noun, an animate noun keeps САМ ("самому Пете", "самого
	президента"), an inanimate one keeps САМЫЙ ("в самом центре", "до самого горизонта"; САМ of "в самом тексте" is
	lost without the neural tagger).
*/
void CMAPost::Rule_SAM()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        int sam = -1, samyj = -1;
        for (int h = 0; h < W.GetHomonymsCount(); h++)
        {
            if (W.GetHomonym(h)->GetLemma() == "САМ")
                sam = h;
            if (W.GetHomonym(h)->GetLemma() == "САМЫЙ")
                samyj = h;
        }
        if (sam == -1 || samyj == -1)
            continue;

        CLineIter next_it = NextNotSpace(it);
        if (next_it == m_Words.end())
            continue;
        bool animate = false, inanimate = false;
        for (int h = 0; h < next_it->GetHomonymsCount(); h++)
        {
            const CHomonym* pH = next_it->GetHomonym(h);
            if (!pH->HasPos(NOUN))
                continue;
            animate = animate || pH->HasGrammem(rAnimative);
            inanimate = inanimate || pH->HasGrammem(rNonAnimative);
        }
        if (animate == inanimate)
            continue;
        W.GetHomonym(animate ? samyj : sam)->m_bDelete = true;
        W.SafeDeleteMarkedHomonyms();
    };
};

/*
	"до" is a preposition with the genitive and a noun, the musical note ("нота до", "до мажор", "в до миноре").
	If the next word can be a genitive or is a number ("до 1960-го года", "до 5 лет"), the note is removed.
*/
void CMAPost::Rule_DO()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "ДО")
            continue;
        if (!W.HasPos(NOUN) || !W.HasPos(PREP))
            continue;

        CLineIter next_it = NextNotSpace(it);
        if (next_it == m_Words.end())
            continue;
        if (next_it->HasDes(ODigits) || next_it->GetHomonymByGrammem(rGenitiv) != -1)
        {
            W.KillHomonymOfPartOfSpeech(NOUN);
        }
    };
};

/*
	"как" and "какой" are also the genitive plural and the instrumental singular of the childish noun "кака". The noun
	is removed from "какой" always and from "как" unless a number or a word of quantity is before it ("много как").
*/
void CMAPost::Rule_KAK()
{
    static const std::set<std::string> quantity = {"МНОГО",     "МАЛО",    "НЕМНОГО", "НЕМАЛО",
                                                   "НЕСКОЛЬКО", "СКОЛЬКО", "СТОЛЬКО", "СКОЛЬКО-НИБУДЬ",
                                                   "МНОЖЕСТВО", "МАССА",   "КУЧА"};
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "КАК" && W.m_strUpperWord != "КАКОЙ")
            continue;
        if (!W.HasPos(NOUN))
            continue;
        if (W.m_strUpperWord == "КАКОЙ")
        {
            W.KillHomonymOfPartOfSpeech(NOUN);
            continue;
        }

        bool quantity_before = false;
        if (it != m_Words.begin())
        {
            CLineIter prev_it = it;
            prev_it--;
            prev_it = BackSpaces(prev_it);
            quantity_before = prev_it->HasDes(ODigits) || prev_it->GetHomonymByPOS(NUMERAL) != -1 ||
                              quantity.find(prev_it->m_strUpperWord) != quantity.end();
        }
        if (!quantity_before)
        {
            W.KillHomonymOfPartOfSpeech(NOUN);
        }
    };
};

bool CMAPost::NounHasObviousPluralContext(CLineIter it)
{
    if (it == m_Words.begin())
        return false;
    it--;
    it = BackSpaces(it);
    CLemWord& W = *it;
    return W.GetHomonymByPOS(NUMERAL) != -1 ||
           W.GetHomonymByPosesandGrammem((1 << ADJ_FULL) | (1 << NUMERAL_P) | (1 << PRONOUN_P), rPlural) != -1;
};

/*
 Правило идет по неизменяемым сущетствительным, которые заканчиваются на "-о".
 Если слева от него стоит числительное (больше "один"), прил., пор.числ или МС-П
 с неомонимичным множественным числом, тогда выходим из правила.
 Иначе удаляем у него омоним множественного числа.
 -Большие пальто
 -их пальто
 +большое пальто
 +первое пальто
 +мое пальто
*/
/*
	это же правило работает для существительных, которые предсказаны
	по шаблону НЕУБИВАЙМЕНЯ (код "яя"), если они заканчиваются на "-o".
	Для того чтобы оотконвертировть эти существительные в единственное число,
	нужно было специально ввести код "яю" ("яю"+ "мн" = "яя")
*/

void CMAPost::Rule_Ideclinable()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!W.HasPos(NOUN))
            continue;
        if (!endswith(W.m_strUpperWord, "О"))
            continue;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            CHomonym* pH = W.GetHomonym(i);
            if ((pH->m_iGrammems & rAllCases) != rAllCases)
                continue;
            if ((pH->m_iGrammems & rAllNumbers) != rAllNumbers)
                continue;

            std::string GramCodes = pH->GetGramCodes();
            // анкод должен быть только один, поскольк это неизменяемое существительное
            if (GramCodes.length() != 2)
                continue;
            if (!NounHasObviousPluralContext(it))
            {
                // отрубаем множественное число
                std::string NewGramCode;
                if (m_pRusGramTab->GetGramCodeByGrammemsAndPartofSpeechIfCan(NOUN, pH->m_iGrammems & ~_QM(rPlural),
                                                                             NewGramCode))
                {
                    LOGV << "apply Rule_Ideclinable to " << W.m_strUpperWord;
                    pH->SetGramCodes(NewGramCode);
                    pH->InitAncodePattern();
                }
                else
                {
                    // например у фамилий на -о нет варианта с ед. числом
                }
            };
        }
    };
};

/*
	Правило идет по всем леммам. Если лемма была найдена в перечне слов,  у которых затруднена
	множественная форма и слово не находится в "объективном множественном контексте", тогда
	удаляем все грамкоды множественного числа у этой леммы.
*/
void CMAPost::Rule_DeadPlurals()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasPos(NOUN))
            continue;
        if (NounHasObviousPluralContext(it))
            continue;
        if (W.IsPredicted())
            continue;
        if (!W.HasGrammem(rSingular))
            continue; // only pluralia
        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            CHomonym* pH = W.GetHomonym(i);
            pH->m_bDelete = false;
            if (pH->HasGrammem(rDeFactoSingTantum))
                if (!pH->DeleteAncodesByGrammemIfCan(rPlural))
                    pH->m_bDelete = true;
        };
        W.SafeDeleteMarkedHomonyms();
    };
};

/*
	Правило идет по всем словам. Если слово омонимично, тогда уничтожаются все омонимы,
	кратких и сравнительных форм относительных прилагательных. Например, для формы "стоял"
	будет уничтожена краткая форма от прилагательного "стоялый", а останется только вариант
	"стоять".

*/
void CMAPost::Rule_RelationalAdjective()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (((W.GetPoses() & ((1 << ADJ_SHORT) | (1 << ADJ_FULL)))) == 0)
            continue;

        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            CHomonym* pH = W.GetHomonym(i);
            pH->m_bDelete = false;
            if (pH->m_iPoses & ((1 << ADJ_SHORT) | (1 << ADJ_FULL)))
            {
                if (!pH->HasGrammem(rQualitative))
                {

                    // только относительные прилагательные
                    if (pH->HasGrammem(rComparative))
                        if (!pH->DeleteAncodesByGrammemIfCan(rComparative))
                            pH->m_bDelete =
                                true; // если не получилось отредактировать анкоды, попробуем адалить весь омоним
                    if (pH->HasPos(ADJ_SHORT))
                        pH->m_bDelete = true;
                }
            }
        }
        W.SafeDeleteMarkedHomonyms();
    };
};

enum QuoteMarkEnum
{
    QuoteMark,
    EOS
};
struct CQuoteMark
{
    QuoteMarkEnum m_TokenType;
    CLineIter m_LineIter;
    bool m_bFirstBeforeLastQuote;
    CQuoteMark() { m_bFirstBeforeLastQuote = false; };
};

/*
в каждом предложении отедльно удаляет кавычки, попутно считая их, всем словам между четной кавычкой (открывающей) и нечетной кавычкой
(закрывающей) ставит помету #QUOTED.  Если для открывающей кавычки Х не было найдено закрывающей до конца предложения,
тогда считается, что последняя
кавычка в предложении закрывает две предыдущих кавычки, например:
Мама сказала: "Я презираю "Единую Россию".

*/
void CMAPost::Rule_QuoteMarks()
{
    //ставим #QUOTED
    size_t QuoteNo = 0;
    CLineIter prev_prev_quote_it = m_Words.end();
    CLineIter prev_quote_it = m_Words.end();

    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.m_bQuoteMark)
        {
            if ((QuoteNo % 2) == 1)
            {
                assert(prev_quote_it != m_Words.end());
                for (CLineIter itt = prev_quote_it; itt != it; itt++)
                    itt->AddDes(OQuoted);
            }
            QuoteNo++;

            prev_prev_quote_it = prev_quote_it;
            prev_quote_it = it;
        }
        if (W.HasDes(OSentEnd))
        {
            if (((QuoteNo % 2) == 1) && QuoteNo > 1)
            {
                assert(prev_prev_quote_it != m_Words.end());
                assert(prev_quote_it != m_Words.end());
                // есть открывающая, но нет закрывающей
                for (CLineIter itt = prev_prev_quote_it; itt != prev_quote_it; itt++)
                    itt->AddDes(OQuoted);
            }
            QuoteNo = 0;
        }
    }

    // Удаление кавычек
    CLineIter prev_it = m_Words.begin();
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        for (; (it != m_Words.end()) && it->m_bQuoteMark; it = m_Words.erase(it))
            if (it->HasDes(OSentEnd))
                prev_it->AddDes(OSentEnd);

        if (it == m_Words.end())
            break;
        if (!it->m_bSpace)
            prev_it = it;
    }
};

/*
приписывает всем ИЛЕ морфологическую интерпретаций
*/
void CMAPost::Rule_ILE()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.HasDes(OLLE))
        {
            LOGV << "apply Rule_ILE to " << W.m_strWord;
            W.DeleteAllHomonyms();
            CHomonym* pNew = W.AddNewHomonym();
            pNew->SetLemma(W.m_strUpperWord);
            auto codes = m_pRusGramTab->GetAllGramCodes(NOUN, rAllCases | rAllNumbers | rAllGenders, 0);
            pNew->SetPredictedWord(codes, m_pRusGramTab->GramCodes().m_InanimIndeclNoun);
        }
    };
};

/*
  ищет последовательность КАК МОЖНО х, где  у х есть омоним [П сравн],
  удаляет леммы КАК  и МОЖНО,   оставляет у х омоним  только на [П сравн].
  Добавляет  х  графету  #КАК_МОЖНО.
*/
void CMAPost::Rule_KAK_MOZHNO()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        // ищем словоформу "как"
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "КАК")
            continue;
        if (W.HasOborot1() != W.HasOborot2())
            continue; // "т.е." - это оборот, его обрабатывать не надо

        // ищем словоформу _"можно"
        CLineIter mozno_it = NextNotSpace(it);
        if (mozno_it == m_Words.end())
            break;
        if (mozno_it->m_strUpperWord != "МОЖНО")
            continue;

        // ищем [П сравн]
        CLineIter compar_it = NextNotSpace(mozno_it);
        if (compar_it == m_Words.end())
            break;
        int iHom = compar_it->GetHomonymByGrammem(rComparative);
        if (compar_it->m_strUpperWord == "БОЛЕЕ" || compar_it->m_strUpperWord == "МЕНЕЕ")
            iHom = compar_it->GetHomonymByPOS(ADV);
        if (iHom == -1)
            continue;
        if (compar_it->HasOborot1() != compar_it->HasOborot2())
            continue; // "т.е." - это оборот, его обрабатывать не надо

        //оставляем только омоним [П сравн]
        compar_it->SetAllOtherHomsDel(iHom);
        compar_it->DeleteMarkedHomonymsBeforeClauses();
        compar_it->m_UnparsedGraphemDescriptorsStr += " #КАК_МОЖНО ";
        m_Words.erase(it);
        m_Words.erase(mozno_it);
        it = compar_it;
    }
};

bool CMAPost::CanBeDubleDelimiter(CLineIter it)
{
    const std::string& WordForm = it->m_strUpperWord;

    return ((WordForm == "ДА") || (WordForm == ",") || (WordForm == "И") || (WordForm == "-"));
};

void CMAPost::Rule_Redublication()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        // если попали в оборот, надо выйти,например, "идем вниз, вниз по лестнице"
        if (W.IsInOborot())
            continue;
        CLineIter last_it = it;
        bool bHasEndOfSent = false;
        while (true)
        {
            CLineIter delimiter_iter = NextNotSpace(last_it);
            if (delimiter_iter == m_Words.end())
                break;
            if (!CanBeDubleDelimiter(delimiter_iter))
                break;
            bHasEndOfSent |= delimiter_iter->HasDes(OSentEnd);

            CLineIter duble_word = NextNotSpace(delimiter_iter);
            if (duble_word == m_Words.end())
                break;
            bHasEndOfSent |= duble_word->HasDes(OSentEnd);
            if (duble_word->m_strUpperWord == "НЕ")
            {
                duble_word = NextNotSpace(duble_word);
                if (duble_word == m_Words.end())
                    break;
                bHasEndOfSent |= duble_word->HasDes(OSentEnd);
            };
            // если попали в оборот, надо выйти,например, "идем вниз, вниз по лестнице"
            if (duble_word->IsInOborot())
                break;
            // это основное  сравнение редупликации!
            if (W.m_strUpperWord != duble_word->m_strUpperWord)
                break;

            last_it = duble_word;
        }

        if (last_it != it)
        {
            CLineIter itt = it;
            itt++;
            while (itt != last_it)
                itt = m_Words.erase(itt);
            m_Words.erase(last_it);
            W.m_UnparsedGraphemDescriptorsStr += " #РЕДУПЛ ";
            if (bHasEndOfSent)
                W.AddDes(OSentEnd);
        }
    }
};

CLineIter CMAPost::PassSpaces(CLineIter it)
{
    while (it != m_Words.end())
    {
        if (!it->m_bSpace)
            break;
        it++;
    };
    return it;
};

CLineIter CMAPost::NextNotSpace(CLineIter it)
{
    if (it == m_Words.end())
        return it;
    it++;
    return PassSpaces(it);
};

CLineIter CMAPost::BackSpaces(CLineIter it)
{
    if (it == m_Words.end())
        it--;

    while (it != m_Words.begin())
    {
        if (!it->m_bSpace)
            break;
        it--;
    };
    return it;
};

void CMAPost::Rule_CHTO_ZA()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "ЧТО")
            continue;
        if (W.HasOborot1() != W.HasOborot2())
            continue;

        CLineIter za_it = NextNotSpace(it);
        if (za_it == m_Words.end())
            return;
        if (za_it->m_strUpperWord != "ЗА")
            continue;
        if (za_it->HasOborot1() != za_it->HasOborot2())
            continue;

        CLineIter noun_it = za_it;
        do
        {
            noun_it = NextNotSpace(noun_it);
            if (noun_it == m_Words.end())
                return;
            if (!m_pRusGramTab->is_left_noun_modifier(noun_it->GetPoses(), 0))
                break;
        } while (!noun_it->HasPos(NOUN));

        if (!noun_it->HasPos(NOUN))
            break;

        std::vector<CFormInfo> Kakoi;
        m_pRusLemmatizer->CreateParadigmCollection(true, "какой", false, false, Kakoi);
        if (Kakoi.empty())
            return;

        std::string GramCodes;
        std::string WordForm;
        for (int j = 0; j < Kakoi[0].GetCount(); j++)
            for (int k = 0; k < noun_it->GetHomonymsCount(); k++)
            {
                const CHomonym* pNoun = noun_it->GetHomonym(k);
                if (m_pRusGramTab->GleicheGenderNumberCase(
                        pNoun->m_CommonGramCode.c_str(), pNoun->GetGramCodes().c_str(), Kakoi[0].GetAncode(j).c_str()))
                {
                    GramCodes += Kakoi[0].GetAncode(j);
                    WordForm = Kakoi[0].GetWordForm(j);
                }
            }
        W.DeleteAllHomonyms();
        CHomonym* pNew = W.AddNewHomonym();
        pNew->SetHomonym(&Kakoi[0]);
        pNew->SetGramCodes(GramCodes);
        MakeLower(WordForm);
        W.SetWordStr(WordForm);
        W.DeleteOborotMarks();
        m_Words.erase(za_it);
    };
};

void CMAPost::InsertComma(CLineIter it)
{
    CLemWord w(morphRussian);
    w.SetWordStr(",");
    w.AddDes(OPun);
    w.m_bComma = true;
    w.m_bArtificial = true;
    w.CreateDefaultHomonym(-1);
    m_Words.insert(it, w);
};

/*
 Ищем  конструкцию типа "вот уже ... как ...",
 например, "вот уже несколько лет как он уехал".
 Переводим  ее в конструкцию
	"вот уже несколько лет прошло, как он уехал".
 Числительное от "вот" до "как" нейронная модель не трогает: в НКРЯ "несколько лет" здесь вн (длительность),
 а вставленному "прошли" нужно подлежащее в им.
*/

void CMAPost::Rule_VOT_UZHE()
{

    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (W.m_strUpperWord != "ВОТ")
            continue;

        CLineIter next_it = NextNotSpace(it);
        if (next_it == m_Words.end())
            return;
        if (next_it->m_strUpperWord != "УЖЕ")
            continue;

        //	дальше десяти слов не надо
        bool bFound = false;
        int WordCount = 0;
        for (; (WordCount < 10) && (next_it != m_Words.end()); next_it++)
        {
            if (next_it->m_strUpperWord == "КАК")
            {
                bFound = true;
                break;
            };
            if (m_pRusGramTab->IsStrongClauseRoot(next_it->GetPoses()))
                break;
            WordCount++;
        };
        if (!bFound)
            break;
        for (CLineIter k = it; k != next_it; k++)
            if (k->HasPos(NUMERAL))
                k->m_bKeepHomonyms = true;

        CLemWord P(morphRussian);
        P.m_bWord = true;
        P.AddDes(ORLE);
        P.AddDes(OLw);
        P.LemmatizeForm("прошли", m_pRusLemmatizer);
        P.SetWordStr("прошли");
        P.m_bArtificial = true;
        P.m_bKeepHomonyms = true;
        m_Words.insert(next_it, P);
        InsertComma(next_it);
    };
}

/*
  программа ищет неузнанные слова, если они написаны с большой буквы, тогда
  оставляем у этого существительно только интерпретацию существительного
	Например:
	 в районе населенного пункта Устьпорочи
	 под горой Рай-Из
*/

void CMAPost::Rule_UnknownNames()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!W.IsPredicted())
            continue;
        if (!W.m_bFirstUpperAlpha)
            continue;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
            W.GetHomonym(i)->m_bDelete = !W.GetHomonym(i)->HasPos(NOUN);
        W.SafeDeleteMarkedHomonyms();
    };
};

/*
	программа ищет словоформу "сорок", если после нее идет
	числительное, тогда  программа уничтожает омоним "сорока" у этой словоформы
	+ триста сорок пятый
	+ сорок один
	? триста сорок пятого убили (триста сорок(птиц) убили пятого)

	так же для "семью": "иметь семью" - здесь не наречие
*/

void CMAPost::Rule_SOROK()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!W.HasPos(NUMERAL))
            continue;
        W.SetHomonymsDel(false);
        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            CHomonym* pH = W.GetHomonym(i);
            if (pH->GetLemma() == "СОРОКА")
            {
                CLineIter next_it = NextNotSpace(it);
                if (next_it == m_Words.end())
                    return;
                if (next_it->GetPoses() & ((1 << NUMERAL) | (1 << NUMERAL_P)))
                    pH->m_bDelete = true;
            }
            if (pH->GetLemma() == "СЕМЬЮ")
            {
                CLineIter next_it = NextNotSpace(it);
                if (next_it == m_Words.end() || !(next_it->GetPoses() & ((1 << NUMERAL) | (1 << NUMERAL_P))))
                    pH->m_bDelete = true;
            }
        }
        W.SafeDeleteMarkedHomonyms();
    }
};

/*
* правило  заменяет анкод неизменяемого существительного на все анкоды всех падежей, чисел и родов
*/
void CMAPost::Rule_ExpandIndeclinableGramcodes()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;

        //ЦБ      С ср,0 -> C ср,им  ср,вн ср,дт
        for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
        {
            if (W.GetHomonym(HomNo)->HasPos(NOUN) && W.GetHomonym(HomNo)->HasGrammem(rIndeclinable) &&
                !W.GetHomonym(HomNo)->HasGrammem(rInitialism))
            {
                CHomonym* pH = W.GetHomonym(HomNo);
                pH->m_CommonGramCode += pH->GetGramCodes();
                auto ancodes = m_pRusGramTab->GleicheAncode1(GenderNumber0, m_pRusGramTab->GramCodes().m_ProductiveNoun,
                                                             pH->GetGramCodes());
                LOGV << "set gramcodes " << ancodes << " to " << W.m_strWord;
                pH->SetGramCodes(ancodes);
            }
        }
    }
}

/*
	программа ищет словоформы, которые не были написаны только заглавными буквами,
	если этому слову приписан омоним с граммемой  "аббр", тогда  этот омоним удаляется.
	Например, для слова "под" будет удален омоним "ПОД" ("поисковый образ документа"), который  должен был быть написан
	большими буквами.
*/

void CMAPost::Rule_Abbreviation()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;

        if (W.HasDes(OUp))
            continue;

        for (int HomNo = 0; HomNo < W.GetHomonymsCount(); HomNo++)
            if (W.GetHomonym(HomNo)->HasGrammem(rInitialism))
                if (W.GetHomonymsCount() > 1 && W.GetHomonym(HomNo)->GetLemma() == W.m_strUpperWord) //свыше 50 проц
                    W.EraseHomonym(HomNo);
                else if (W.GetHomonym(HomNo)->m_lPradigmID != UnknownParadigmId)
                {
                    // a predicted homonym has no paradigm to choose the gramcodes from (`тонно-км` failed in GetAncode)
                    CHomonym* pH = W.GetHomonym(HomNo);
                    std::vector<CFormInfo> Paradigms;
                    CFormInfo P;
                    std::string AnCodes;
                    m_pRusLemmatizer->CreateParadigmFromID(pH->m_lPradigmID, P);
                    pH->m_CommonGramCode += pH->GetGramCodes();
                    AnCodes = pH->GetGramCodes();
                    pH->SetGramCodes("");
                    std::string xx = P.GetAncode(0);
                    for (long k = 0; k < P.GetCount(); k++)
                        if (m_pRusGramTab->GleicheAncode1(0, pH->m_CommonGramCode + pH->GetGramCodes(),
                                                          P.GetAncode(k)) == "" &&
                            (m_pRusGramTab->GetAllGrammems(P.GetAncode(k).c_str()) &
                             m_pRusGramTab->GetAllGrammems(AnCodes.c_str())) ==
                                m_pRusGramTab->GetAllGrammems(P.GetAncode(k).c_str()) &&
                            m_pRusGramTab->GetPartOfSpeech(P.GetAncode(k).c_str()) ==
                                m_pRusGramTab->GetPartOfSpeech(AnCodes.c_str()))
                            pH->SetGramCodes(pH->GetGramCodes() + P.GetAncode(k));
                    // no gramcode fits (`сс`, `ла`: the indeclinable abbreviations СС, ЛА written in lowercase):
                    // the homonym keeps its gramcodes, a homonym without gramcodes breaks the next rules and the output
                    if (pH->GetGramCodes().empty())
                        pH->SetGramCodes(AnCodes);
                }
    };
};

/*
	the paradigm of an adjective (ADJ_FULL): the paradigm of the lemma (bLemma) or a paradigm with this form
*/
uint32_t CMAPost::GetAdjectiveParadigmId(std::string WordForm, bool bLemma) const
{
    std::vector<CFormInfo> Paradigms;
    m_pRusLemmatizer->CreateParadigmCollection(bLemma, WordForm, false, false, Paradigms);
    for (auto& p : Paradigms)
        if (m_pRusGramTab->GetPartOfSpeech(p.GetAncode(0).c_str()) == ADJ_FULL)
            return p.GetParadigmId();
    return UnknownParadigmId;
}

/*
	Adverbs derived from adjectives: "по-английски", "по-морски" (the lemma of the adjective in -ий/-ой without -й),
	"по-восточному", "по-лисьи" (a form of the adjective).
	A predicted word gets the only homonym ADV. The adverb (predicted or from the dictionary) gets the paradigm of
	the adjective (CHomonym::m_AdjectiveParadigmId), which is used by the semantics and the translation
	("speak English", "in the Eastern fashion").
*/
void CMAPost::Rule_AdverbFromAdjectives()
{
    const std::string prefix = "ПО-";
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        if (!startswith(W.m_strUpperWord, prefix))
            continue;
        std::string rest = W.m_strUpperWord.substr(prefix.length());
        uint32_t AdjectiveParadigmId = UnknownParadigmId;
        if (endswith(rest, "СКИ") || endswith(rest, "ЦКИ"))
        {
            std::string stem = rest.substr(0, rest.length() - std::string("И").length());
            AdjectiveParadigmId = GetAdjectiveParadigmId(stem + "ИЙ", true);
            if (AdjectiveParadigmId == UnknownParadigmId)
                AdjectiveParadigmId = GetAdjectiveParadigmId(stem + "ОЙ", true);
        }
        // "по-восточному", "по-лисьи": a form of the adjective
        if (AdjectiveParadigmId == UnknownParadigmId)
            AdjectiveParadigmId = GetAdjectiveParadigmId(rest, false);
        if (AdjectiveParadigmId == UnknownParadigmId)
            continue;

        if (W.IsPredicted())
        {
            W.DeleteAllHomonyms();
            CHomonym* pNew = W.AddNewHomonym();
            pNew->SetLemma(W.m_strUpperWord);
            std::string NewGramCode;
            m_pRusGramTab->GetGramCodeByGrammemsAndPartofSpeechIfCan(ADV, 0, NewGramCode);
            pNew->SetPredictedWord(NewGramCode);
        }
        for (int i = 0; i < W.GetHomonymsCount(); i++)
            if (W.GetHomonym(i)->HasPos(ADV))
                W.GetHomonym(i)->m_AdjectiveParadigmId = AdjectiveParadigmId;
    }
};

/*
	The weights of the homonyms from Dicts/Morph/Russian/HomonymFixList.txt (see CHomonymFixList), the other homonyms
	have the weight 1.
*/
void CMAPost::Rule_HomonymFixList()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
        m_HomonymFixList.Apply(*it);
}

/*
	A homonym whose weight (HomonymFixList.txt) is 100000 times less than the weight of another homonym of
	the word is removed always: a rare word of Wiktionary that is a homonym of a frequent word ("По" in "Эдгар По" and
	the preposition "по"). The homonyms not listed in HomonymFixList.txt have the weight 1, so the line of the frequent
	homonym with the weight 100000 is enough. This is a crutch until a contextual disambiguation.
*/
const long RareHomonymRatio = 100000;

void CMAPost::Rule_DeleteRareHomonyms()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.GetHomonymsCount() < 2)
            continue;
        long max_weight = 0;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
            max_weight = std::max(max_weight, W.GetHomonym(i)->m_lFreqHom);
        bool found = false;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
        {
            long weight = W.GetHomonym(i)->m_lFreqHom;
            W.GetHomonym(i)->m_bDelete = weight > 0 && max_weight / weight >= RareHomonymRatio;
            found = found || W.GetHomonym(i)->m_bDelete;
        }
        if (found)
            W.SafeDeleteMarkedHomonyms();
    }
}

/*
	the first word of a sentence: no word before it in the text or after the end of the previous sentence
	(punctuation, quotes and dashes are skipped: `— Дэн, ответил он`)
*/
bool CMAPost::IsSentenceStart(CLineIter it) const
{
    while (it != m_Words.begin())
    {
        it--;
        if (it->HasDes(OSentEnd))
            return true;
        if (it->m_bSpace || it->HasDes(OPun) || it->HasDes(OOpn) || it->HasDes(OCls))
            continue;
        return false;
    }
    return true;
}

/*
	An unknown word written with a capital letter is often a proper name (`директор Дамблдор`, `Арлен Дюваль`),
	but the prediction of a noun is an inanimate common noun. The rule adds the most frequent personal name or
	surname of the same suffix (CLemmatizer::PredictProperName, animate in aot), unless the word is the first word
	of a sentence, is written in capitals, is written in lowercase somewhere else in the text or has a name already.
	It runs before Rule_Fio, that builds `Арлен Дюваль` with it.
*/
void CMAPost::Rule_PredictProperNames()
{
    std::set<std::string> lowercase;
    for (const auto& W : m_Words)
        if (W.HasDes(OLw))
            lowercase.insert(W.m_strUpperWord);
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE) || !W.HasDes(OUpLw) || !W.IsPredicted())
            continue;
        if (lowercase.find(W.m_strUpperWord) != lowercase.end())
            continue;
        if (IsSentenceStart(it))
            continue;
        bool has_name = false;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
            if ((W.GetHomonym(i)->m_iGrammems | W.GetHomonym(i)->m_TypeGrammems) & (_QM(rName) | _QM(rSurName)))
                has_name = true;
        if (has_name)
            continue;
        std::vector<CFormInfo> paradigms;
        if (!m_pRusLemmatizer->PredictProperName(m_pRusGramTab, W.m_strWord, paradigms))
            continue;
        LOGV << "apply Rule_PredictProperNames to " << W.m_strWord;
        CHomonym* pH = W.AddNewHomonym();
        pH->SetHomonym(&paradigms[0]);
    }
}

/*
	если слово  пришло из словаря имен, и было написано с маленькой  буквы
	нужно удалить такую интерпретацию
*/
void CMAPost::Rule_FilterProperName()
{
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(OLw))
            continue;
        for (int i = 0; i < W.GetHomonymsCount(); i++)
            W.GetHomonym(i)->m_bDelete = ((W.GetHomonym(i)->m_iGrammems | W.GetHomonym(i)->m_TypeGrammems) &
                                          (_QM(rSurName) | _QM(rName) | _QM(rPatronymic) | _QM(rToponym))) > 0;
        W.SafeDeleteMarkedHomonyms();
    }
}

/*
	если слово  является отчеством, тогда его лемма будет именем,
	например Иванович -> Иван
	Процедура заменяет лемму "Иван" на нормальную форму  отчества.
	Например, Ивановичем -> Иванович
			  Ивановной  -> Ивановна
*/
void CMAPost::Rule_ChangePatronymicLemmas()
{

    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (!W.HasDes(ORLE))
            continue;
        int HomNo = W.GetHomonymByGrammem(rPatronymic);
        if (HomNo == -1)
            continue;
        CHomonym* pH = W.GetHomonym(HomNo);

        std::vector<CFormInfo> Paradigms;
        m_pRusLemmatizer->CreateParadigmCollection(false, W.m_strWord, true, true, Paradigms);
        for (long k = 0; k < Paradigms.size(); k++)
            if (Paradigms[k].GetSrcAncode() == pH->GetGramCodes())
            {
                for (uint16_t j = 0; j < Paradigms[k].GetCount(); j++)
                {
                    uint64_t g;
                    m_pRusGramTab->GetGrammems(Paradigms[k].GetAncode((uint16_t)j).c_str(), g);
                    if ((g & _QM(rPatronymic)) && (g & _QM(rNominativ)) && (g & _QM(rSingular)) &&
                        (rAllGenders & g & pH->m_iGrammems))
                    {
                        pH->SetLemma(Paradigms[k].GetWordForm(j));
                        break;
                    }
                };
                break;
            };
    }
};

void CMAPost::SolveAmbiguityUsingRuleForTwoPredicates(CLineIter start, CLineIter end)
{
    for (CLineIter root = start; root != end; root++)
    {
        CLemWord& RootWord = *root;
        if (RootWord.GetHomonymsCount() != 1 || !m_pRusGramTab->IsStrongClauseRoot(RootWord.GetHomonym(0)->m_iPoses))
            continue;

        bool bHasAnalytical = false;
        for (CLineIter it = start; it != end; it++)
        {
            CLemWord& W = *it;
            // аналитические  формы еще не собраны, мы не имеем  право убивать омонимы у вспом. глаголов
            bHasAnalytical = bHasAnalytical || W.HasAnalyticalBeRus();
        }

        for (CLineIter it = start; it != end; it++)
        {
            CLemWord& W = *it;
            if (W.HasAnalyticalBeRus() || it == root)
                continue;

            if (W.GetHomonymsCount() > 1 && m_pRusGramTab->IsStrongClauseRoot(W.GetPoses()))
            {
                W.SetHomonymsDel(false);
                for (int i = 0; i < W.GetHomonymsCount(); i++)
                {
                    CHomonym* pH = W.GetHomonym(i);
                    if (bHasAnalytical)
                        if (pH->HasPos(PARTICIPLE_SHORT) || pH->HasPos(ADJ_SHORT) || pH->HasPos(PREDK))
                            continue;

                    pH->m_bDelete = m_pRusGramTab->IsStrongClauseRoot(pH->m_iPoses);
                }
                W.SafeDeleteMarkedHomonyms();
            }
        }
        break;
    }
}

void CMAPost::Rule_TwoPredicates()
{
    CLineIter start = m_Words.begin();
    size_t PeriodSize = 0;
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        CLemWord& W = *it;
        if (W.HasDes(OSentEnd) || W.HasDes(OPun) || W.m_strUpperWord == "И" || W.m_strUpperWord == "ИЛИ")
        {
            CLineIter end_it = it;
            if (W.HasDes(OSentEnd))
                end_it++;
            SolveAmbiguityUsingRuleForTwoPredicates(start, end_it);
            start = it;
            PeriodSize = 0;
        }
        if (PeriodSize > 10)
            start++;
        else
            PeriodSize++;
    }
    if (PeriodSize > 1)
        SolveAmbiguityUsingRuleForTwoPredicates(start, m_Words.end());
}
