#include "HomonymFixList.h"
#include "LemWord.h"
#include "nlp_base/agramtab/agramtab.h"

#include <fstream>

void CHomonymFixList::Load(const std::string& path, const CAgramtab* gramtab)
{
    m_pGramTab = gramtab;
    m_Items.clear();
    std::ifstream inp(path);
    if (!inp.is_open())
        throw CExpc("cannot open %s", path.c_str());
    std::string line, form;
    int line_no = 0;
    while (std::getline(inp, line))
    {
        line_no++;
        Trim(line);
        if (line.empty())
            continue;
        auto elems = split_string(line, ' ');
        if (elems.size() != 4 && elems.size() != 5)
            throw CExpc("%s:%i: a line must be FORM LEMMA POS [GRAMMEMS] WEIGHT|KEEP", path.c_str(), line_no);
        CItem item;
        item.m_Lemma = elems[1];
        item.m_bKeep = elems.back() == "KEEP";
        item.m_Weight = item.m_bKeep ? 0 : atol(elems.back().c_str());
        if (!item.m_bKeep && item.m_Weight <= 0)
            throw CExpc("%s:%i: bad weight", path.c_str(), line_no);
        item.m_Grammems = 0;
        if (elems.size() == 5)
        {
            std::string s = elems[2] + " " + elems[3];
            if (!gramtab->ProcessPOSAndGrammemsIfCan(s.c_str(), &item.m_Pos, &item.m_Grammems))
                throw CExpc("%s:%i: bad part of speech or grammems", path.c_str(), line_no);
        }
        else
        {
            item.m_Pos = gramtab->GetPartOfSpeechByStr(elems[2]);
            if (item.m_Pos == UnknownPartOfSpeech)
                throw CExpc("%s:%i: bad part of speech", path.c_str(), line_no);
        }
        if (elems[0] != "*")
            form = elems[0];
        if (form.empty())
            throw CExpc("%s:%i: no form before \"*\"", path.c_str(), line_no);
        m_Items[form].push_back(item);
    }
}

bool CHomonymFixList::Match(const CItem& item, const CHomonym& h) const
{
    if (h.GetLemma() != item.m_Lemma)
        return false;
    const std::string& codes = h.GetGramCodes();
    for (size_t k = 0; k + 1 < codes.size(); k += 2)
    {
        part_of_speech_mask_t poses = 0;
        grammems_mask_t grammems = 0;
        if (!m_pGramTab->GetPartOfSpeechAndGrammems((const BYTE*)codes.c_str() + k, poses, grammems))
            continue;
        part_of_speech_mask_t pos = (part_of_speech_mask_t)1 << item.m_Pos;
        bool pos_ok = (pos & poses) != 0 || (m_pGramTab->is_morph_adj(pos) && m_pGramTab->is_morph_adj(poses)) ||
                      (m_pGramTab->is_verb_form(pos) && m_pGramTab->is_verb_form(poses));
        if (!pos_ok)
            continue;
        grammems |= h.m_TypeGrammems;
        if ((grammems & item.m_Grammems) == item.m_Grammems)
            return true;
    }
    return false;
}

void CHomonymFixList::Apply(CLemWord& w) const
{
    auto it = m_Items.find(w.m_strUpperWord);
    if (it == m_Items.end())
        return;
    for (int i = 0; i < w.GetHomonymsCount(); i++)
    {
        CHomonym* h = w.GetHomonym(i);
        for (const auto& item : it->second)
            if (Match(item, *h))
            {
                if (item.m_bKeep)
                    h->m_bNeuralKeep = true;
                else
                    h->m_lFreqHom = item.m_Weight;
                break;
            }
    }
}
