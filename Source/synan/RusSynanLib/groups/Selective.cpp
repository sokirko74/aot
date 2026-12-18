// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Syntax Analysis (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Igor Nozhov, Alexey Sokirko

#include "RusFormatCaller.h"

struct CSelectiveWord
{
    std::string m_Lemma;
    uint64_t m_Numder;
    CSelectiveWord(const std::string& Lemma, uint64_t Numder)
    {
        m_Lemma = Lemma;
        m_Numder = Numder;
    };
};

const int g_iSelectiveWordsCount = 6;
const CSelectiveWord g_strSelectiveWords[g_iSelectiveWordsCount] = {
    CSelectiveWord("КАКОЙ", rAllNumbers),        CSelectiveWord("МНОГИЕ", (1 << rPlural)),
    CSelectiveWord("НЕКОТОРЫЕ", (1 << rPlural)), // ?*"некоторый  из нас"
    CSelectiveWord("КАЖДЫЙ", (1 << rSingular)),  // "???каждые из нас"
    CSelectiveWord("ОДИН", rAllNumbers),         CSelectiveWord("ЛЮБОЙ", rAllNumbers)};

// todo: may be it can be replaced with nonzero check
int CountBits(uint64_t value)
{
    int count = 0;
    for (int i = 0; i < 64; i++)
    {
        count += (value >> i) & 1;
    }
    return count;
}

bool CanNumeralBeNoun(const std::string& s)
{
    return s == "ДВОЕ" || s == "ТРОЕ" || s == "ЧЕТВЕРО" || s == "ПЯТЕРО" || s == "ШЕСТЕРО" || s == "СЕМЕРО" ||
           s == "ВОСЬМЕРО" || s == "ДЕВЯТЕРО" || s == "ДЕСЯТЕРО" || s == "ОБА";
};

/*
 Например:
  многие из этих людей
  одной из великих реформ
  второй из нас 
  какую из вас он выберет 
  самый красивый из нас
  красивейший из нас 
*/
bool CRusFormatCaller::format_for_selective_groups(CGroup& G)
{
    const CSynPlmLine& first_word_plm = sent[G.m_iFirstWord];
    size_t next_word;

    if (first_word_plm.m_UnitType == EClause)
        return false;
    int gr_num = get_maximal_group_no(G.m_iFirstWord);
    if (gr_num == -1)
    {

        int i = 0;
        for (; i < g_iSelectiveWordsCount; i++)
            if (first_word_plm.is_lemma(g_strSelectiveWords[i].m_Lemma))
                break;

        //  если совпало с одним словом из перечня
        if (i < g_iSelectiveWordsCount)
        {
            /*
			 проверяем число 
			*/
            if ((first_word_plm.GetGrammems() & g_strSelectiveWords[i].m_Numder) == 0)
                return false;

            next_word = G.m_iFirstWord + 1;
        }
        else
            /*
			 если это прилагательное, которые заканчивается на "ШИЙ" 
			 (синтетическая превосходная степень)
			*/
            if (first_word_plm.HasPOS(ADJ_FULL))
            {
                if (!endswith(first_word_plm.get_lemma(), "ШИЙ"))
                {
                    return false;
                }
                next_word = G.m_iFirstWord + 1;
            }
            else
                /*
			 если это порядковое чилительное 
			*/
                if (first_word_plm.HasPOS(NUMERAL_P) || (first_word_plm.HasPOS(NUMERAL))) //42 из наиболее важных стран
                {
                    next_word = G.m_iFirstWord + 1;
                }
                else
                    // "Двое  из нас"
                    if (CanNumeralBeNoun(first_word_plm.get_lemma()))
                    {
                        next_word = G.m_iFirstWord + 1;
                    }
                    else
                        next_word = sent.size();
    }
    /*
	  если это случаи "самый красивый из нас"
	 */
    else
    {
        if (GetGroups()[gr_num].m_GroupType != MODIF_ADJ)
            return false;

        if (!first_word_plm.is_lemma("САМЫЙ"))
            return false;
        next_word = GetGroups()[gr_num].m_iLastWord + 1;
    }

    if (next_word >= sent.size())
        return false;

    /*
	 дальше должна идти предложная группы с предлогом из+Р
	*/
    int next_gr_num = get_maximal_group_no(next_word);
    if (next_gr_num == -1)
        return false;

    const CGroup& prep_gr = GetGroups()[next_gr_num];
    if ((prep_gr.m_GroupType != PREP_NOUN) || !sent[prep_gr.m_iFirstWord].is_lemma("ИЗ"))
        return false;

    G.m_iLastWord = prep_gr.m_iLastWord;
    G.m_GroupType = SELECTIVE_GR;
    //проверяем род по главному слову после предлога (не по последнему слову: "одной из задач года") и удаляем лишние граммемы
    if (prep_gr.m_iFirstWord + 1 > prep_gr.m_iLastWord)
        return false;
    uint64_t LWGen = sent[get_main_word(prep_gr.m_iFirstWord + 1)].GetGrammems() & rAllGenders;
    if ((sent[G.m_iFirstWord].GetGrammems() & rAllGenders) > 0 && LWGen > 0 &&
        ((sent[G.m_iFirstWord].GetGrammems() & rAllGenders & LWGen) == 0))
        return false;
    if (CountBits(LWGen) == 1)
        sent[G.m_iFirstWord].SetGrammems(sent[G.m_iFirstWord].GetGrammems() & ~rAllGenders | LWGen);

    G.SetGrammems(sent[G.m_iFirstWord].GetGrammems());
    G.m_MainGroup = get_maximal_group(G.m_iFirstWord);
    create_syn_rel(G, get_main_word(G.m_iFirstWord), get_main_word(prep_gr.m_iFirstWord), SELECTIVE_GR);
    return true;
}
