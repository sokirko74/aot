// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Syntax Analysis (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Igor Nozhov, Alexey Sokirko

#include "../StdSynan.h"
#include "RusFormatCaller.h"

// the utf-8 word starts with an ASCII uppercase letter
static bool is_ascii_upper_first(const std::string& word)
{
    return !word.empty() && word[0] >= 'A' && word[0] <= 'Z';
}

//цепочка иностранных лексем
bool CRusFormatCaller::format_for_foreign_term(CGroup& G)
{
    if (W1.HasFlag(fl_ile))
    {
        for (int j = G.m_iFirstWord;
             (j < sent.size()) && (sent[j].HasFlag(fl_ile) || (sent[j].HasFlag(fl_digit) && j > G.m_iFirstWord &&
                                                               is_ascii_upper_first(sent[j - 1].get_word())));
             j++) //Corning представит Gorilla Glass 3 на CES 2013
        {
            // возможно, что иностранная лексема вошла куда-то, тогда надо выйти
            if (get_maximal_group(j).size() > 1)
                return false;
            G.m_iLastWord = j;
        }

        if (G.m_iLastWord == G.m_iFirstWord)
            return false;
        G.SetGrammems(W1.GetGrammems());
        G.m_MainGroup.m_iFirstWord = G.m_iFirstWord;
        G.m_MainGroup.m_iLastWord = G.m_iLastWord;
        G.m_GroupType = FOREIGN_TERM;
        G.m_Cause = "foreign words";
        return true;
    }
    else
        return false;
}
