// The neural disambiguation after the rules of CMAPost (see NeuralTagger.h)

#include "MAPostMain.h"

#include <cmath>

namespace
{

std::string replace_all(std::string s, const std::string& from, const std::string& to)
{
    for (size_t i = s.find(from); i != std::string::npos; i = s.find(from, i + to.size()))
        s.replace(i, from.size(), to);
    return s;
}

// the lemma as in the vocabulary of the model: upper case, Ё -> Е
std::string norm_lemma(std::string s)
{
    MakeUpper(s);
    return replace_all(s, "Ё", "Е");
}

struct CReading
{
    std::string m_Lemma;
    part_of_speech_t m_Pos;
    grammems_mask_t m_Grammems;
};

} // namespace

void CMAPost::LoadNeuralTagger(const std::string& dir, double threshold, int threads)
{
    auto t = std::make_unique<CNeuralTagger>();
    t->Load(dir, threads);
    m_pNeuralTagger = std::move(t);
    m_NeuralThreshold = threshold;
}

void CMAPost::Rule_NeuralTagger()
{
    if (!m_pNeuralTagger)
        return;
    std::vector<CLineIter> sent;
    for (CLineIter it = m_Words.begin(); it != m_Words.end(); it++)
    {
        if (it->m_bDeleted || it->m_bSpace || it->m_bArtificial)
            continue;
        sent.push_back(it);
        if (it->HasDes(OSentEnd))
        {
            NeuralTagSentence(sent);
            sent.clear();
        }
    }
    if (!sent.empty())
        NeuralTagSentence(sent);
}

/*
 The candidates of a word are the readings of its form in the dictionary (as in the training, `TestLem` of a lower case
 form with Ё -> Е): a lemma, a part of speech, the grammems of one gramcode. A gramcode of a homonym kept by the rules
 corresponds to a reading with the same lemma, part of speech and grammems (an indeclinable reading `0` covers all the
 gramcodes the rules expanded it to). The softmax goes over the readings of the kept homonyms only; if the best one
 has the probability >= m_NeuralThreshold, the homonyms and gramcodes of the other readings are deleted.
The model does not choose the gender of КОТОРЫЙ (котором: мр or ср), it hardly learns the agreement with the antecedent
(19 of 35 right on the test split, "Перед началом, в котором"), the syntax checks it (ПРИДАТ_ОПР): the readings of
КОТОРЫЙ that differ only by the gender are one class, their probabilities are summed and all of them are kept.
 A word is left as is if a rule chose its homonyms (m_bKeepHomonyms), if any of its gramcodes has no reading (a lemma
changed by the rules: `КТО?` of a fixed collocation, a patronymic) or if it is not in the dictionary. The words of the
oborots are disambiguated as the others ("для" of "для того чтобы": ДЛЯ, not ДЛИТЬ; "на этот раз": РАЗ вн; "а потом":
ПОТОМ, not ПОТ); the syntax builds the oborots by the word forms.
*/
void CMAPost::NeuralTagSentence(const std::vector<CLineIter>& sent)
{
    const CAgramtab* gramtab = m_pRusGramTab;
    grammems_mask_t zero = 0;
    for (grammem_t g = 0; g < gramtab->GetGrammemsCount(); g++)
        if (std::string(gramtab->GetGrammemStr(g)) == "0")
            zero = _QM(g);

    std::vector<std::string> words;
    std::vector<std::vector<CReading>> readings(sent.size());
    std::vector<std::vector<CNeuralTagger::CCandidate>> cands(sent.size());
    for (size_t i = 0; i < sent.size(); i++)
    {
        const CLemWord& w = *sent[i];
        words.push_back(w.m_strWord);
        if (!w.m_bWord || w.GetHomonymsCount() == 0 || w.m_bKeepHomonyms)
            continue;
        std::string form = w.m_strWord;
        MakeLower(form);
        form = replace_all(form, "ё", "е");
        std::vector<CFormInfo> paradigms;
        m_pRusLemmatizer->CreateParadigmCollection(false, form, false, true, paradigms);
        for (auto& f : paradigms)
        {
            if (!f.m_bFound)
                continue;
            std::string lemma = norm_lemma(f.GetWordForm(0));
            std::string codes = f.GetSrcAncode();
            part_of_speech_t pos = gramtab->GetPartOfSpeech(codes.c_str());
            for (size_t k = 0; k + 1 < codes.size(); k += 2)
            {
                grammems_mask_t g = 0;
                gramtab->GetGrammems(codes.c_str() + k, g);
                bool dup = false;
                for (auto& r : readings[i])
                    dup = dup || (r.m_Lemma == lemma && r.m_Pos == pos && r.m_Grammems == g);
                if (dup)
                    continue;
                readings[i].push_back({lemma, pos, g});
                CNeuralTagger::CCandidate c{lemma, gramtab->GetPartOfSpeechStr(pos), {}};
                for (grammem_t b = 0; b < gramtab->GetGrammemsCount(); b++)
                    if (g & _QM(b))
                        c.m_Grammems.push_back(gramtab->GetGrammemStr(b));
                cands[i].push_back(c);
            }
        }
        if (readings[i].size() < 2)
        {
            readings[i].clear();
            cands[i].clear();
        }
    }
    bool any = false;
    for (auto& c : cands)
        any = any || !c.empty();
    if (!any)
        return;
    auto scores = m_pNeuralTagger->Score(words, cands);

    for (size_t i = 0; i < sent.size(); i++)
    {
        if (scores[i].empty())
            continue;
        CLemWord& w = *sent[i];
        const auto& rs = readings[i];
        // the readings of every gramcode of every homonym
        std::vector<std::vector<std::vector<size_t>>> match(w.GetHomonymsCount());
        std::vector<bool> allowed(rs.size(), false);
        bool ok = true;
        for (size_t h = 0; ok && h < w.GetHomonymsCount(); h++)
        {
            const CHomonym* pH = w.GetHomonym(h);
            const std::string& codes = pH->GetGramCodes();
            if (codes.empty() || codes[0] == '?')
            {
                ok = false;
                break;
            }
            std::string lemma = norm_lemma(pH->GetLemma());
            for (size_t k = 0; ok && k + 1 < codes.size(); k += 2)
            {
                grammems_mask_t g = 0;
                gramtab->GetGrammems(codes.c_str() + k, g);
                part_of_speech_t pos = gramtab->GetPartOfSpeech(codes.c_str() + k);
                std::vector<size_t> m;
                for (size_t r = 0; r < rs.size(); r++)
                    if (rs[r].m_Lemma == lemma && rs[r].m_Pos == pos &&
                        (rs[r].m_Grammems == g || ((rs[r].m_Grammems & zero) && (g & ~zero & ~rs[r].m_Grammems) == 0)))
                        m.push_back(r);
                if (m.empty())
                    ok = false;
                for (size_t r : m)
                    allowed[r] = true;
                match[h].push_back(m);
            }
        }
        if (!ok)
            continue;
        // the class of a reading: the first reading equal to it (КОТОРЫЙ: up to the gender)
        std::vector<size_t> cls(rs.size());
        for (size_t r = 0; r < rs.size(); r++)
        {
            cls[r] = r;
            if (rs[r].m_Lemma == "КОТОРЫЙ")
                for (size_t q = 0; q < r; q++)
                    if (rs[q].m_Lemma == rs[r].m_Lemma && rs[q].m_Pos == rs[r].m_Pos &&
                        (rs[q].m_Grammems & ~rAllGenders) == (rs[r].m_Grammems & ~rAllGenders))
                    {
                        cls[r] = cls[q];
                        break;
                    }
        }
        size_t n_allowed = 0;
        double max_s = -1e30;
        for (size_t r = 0; r < rs.size(); r++)
            if (allowed[r])
            {
                n_allowed++;
                max_s = std::max(max_s, (double)scores[i][r]);
            }
        double z = 0;
        std::vector<double> p_cls(rs.size(), 0);
        for (size_t r = 0; r < rs.size(); r++)
            if (allowed[r])
            {
                double e = std::exp(scores[i][r] - max_s);
                z += e;
                p_cls[cls[r]] += e;
            }
        size_t best = std::max_element(p_cls.begin(), p_cls.end()) - p_cls.begin();
        size_t n_cls = 0;
        for (size_t r = 0; r < rs.size(); r++)
            n_cls += (p_cls[r] > 0);
        if (n_allowed < 2 || n_cls < 2)
            continue;
        if (p_cls[best] / z < m_NeuralThreshold)
        {
            SetNeuralHomonymWeights(w, match, scores[i], allowed, max_s);
            continue;
        }

        for (size_t h = 0; h < w.GetHomonymsCount(); h++)
        {
            CHomonym* pH = w.GetHomonym(h);
            std::string codes = pH->GetGramCodes(), kept;
            for (size_t k = 0; k < match[h].size(); k++)
                for (size_t r : match[h][k])
                    if (cls[r] == best)
                    {
                        kept += codes.substr(2 * k, 2);
                        break;
                    }
            // a homonym with KEEP of HomonymFixList.txt stays as is
            if (kept.empty() && pH->m_bNeuralKeep)
                continue;
            pH->m_bDelete = kept.empty();
            if (!kept.empty() && kept != codes)
            {
                pH->SetGramCodes(kept);
                pH->InitAncodePattern();
            }
        }
        w.SafeDeleteMarkedHomonyms();
    }
}

/*
 The model is not sure (the best reading has the probability < m_NeuralThreshold): the probabilities of the homonyms
 (the sum over the readings of a homonym) become their weights m_lFreqHom from 1 to 50, the best homonym gets 50.
 The syntax prefers a clause variant whose homonym is 50 times more frequent (CClause::AddVariantWeightWithHomOneToFifty),
 so a homonym with less than 1/50 of the probability of the best one loses to it. A homonym with less than 1/1000 of it
 (NeuralDeleteRatio) is deleted ("то ли": the measure ЛИ С). The weights of HomonymFixList.txt greater than 50 (the
 homonyms that the syntax deletes by the ratio 1000, DeleteHomOneToThousand) are kept.
*/
void CMAPost::SetNeuralHomonymWeights(CLemWord& w, const std::vector<std::vector<std::vector<size_t>>>& match,
                                      const std::vector<float>& scores, const std::vector<bool>& allowed, double max_s)
{
    for (size_t h = 0; h < w.GetHomonymsCount(); h++)
        if (w.GetHomonym(h)->m_lFreqHom > MaxNeuralHomonymWeight)
            return;
    // all the homonyms have KEEP of HomonymFixList.txt: the model does not touch the word (no weights either)
    bool all_keep = true;
    for (size_t h = 0; h < w.GetHomonymsCount(); h++)
        all_keep = all_keep && w.GetHomonym(h)->m_bNeuralKeep;
    if (all_keep)
        return;
    std::vector<double> p(w.GetHomonymsCount(), 0);
    double best = 0;
    for (size_t h = 0; h < w.GetHomonymsCount(); h++)
    {
        std::vector<bool> used(scores.size(), false);
        for (const auto& m : match[h])
            for (size_t r : m)
                if (allowed[r] && !used[r])
                {
                    used[r] = true;
                    p[h] += std::exp(scores[r] - max_s);
                }
        best = std::max(best, p[h]);
    }
    if (best <= 0)
        return;
    for (size_t h = 0; h < w.GetHomonymsCount(); h++)
    {
        CHomonym* pH = w.GetHomonym(h);
        pH->m_lFreqHom = std::max(1L, std::lround(MaxNeuralHomonymWeight * p[h] / best));
        // a homonym 1000 times less probable than the best one is deleted, as the syntax deletes a homonym 1000 times
        // less frequent (DeleteHomOneToThousand): "то ли": ЛИ ЧАСТ 0.84, ЛИ СОЮЗ 0.16, the measure ЛИ С 0.00001
        if (p[h] * NeuralDeleteRatio < best && !pH->m_bNeuralKeep)
            pH->m_bDelete = true;
    }
    w.SafeDeleteMarkedHomonyms();
    w.m_bNeuralWeights = true;
}
