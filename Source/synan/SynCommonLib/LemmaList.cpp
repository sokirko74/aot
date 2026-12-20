#include "LemmaList.h"
#include "fstream"

CLemmaList::CLemmaList()
{
    m_Poses = 0;
};

void CLemmaList::set_poses(part_of_speech_mask_t poses)
{
    m_Poses = poses;
}

void CLemmaList::add_lemma(const std::string& lemma)
{
    std::string upperLemma = lemma;
    MakeUpper(upperLemma);
    m_WordDict.insert(upperLemma);
}

// true if the string has no lowercase letters for sure: ASCII without a-z and Russian capitals (D0 80..D0 AF);
// other letters go to MakeUpper
static bool is_surely_upper(const std::string& s)
{
    for (size_t i = 0; i < s.size(); ++i)
    {
        unsigned char c = s[i];
        if (c < 0x80)
        {
            if (c >= 'a' && c <= 'z')
                return false;
        }
        else if (c == 0xD0 && i + 1 < s.size() && (unsigned char)s[i + 1] >= 0x80 && (unsigned char)s[i + 1] <= 0xAF)
            ++i;
        else
            return false;
    }
    return true;
}

// the lemmas of the morphology are uppercase, so the usual lookup does not convert anything
bool CLemmaList::find_upper(const std::string& lemma) const
{
    if (is_surely_upper(lemma))
        return m_WordDict.find(lemma) != m_WordDict.end();
    std::string upperLemma = lemma;
    MakeUpper(upperLemma);
    return m_WordDict.find(upperLemma) != m_WordDict.end();
}

bool CLemmaList::has_lemma(const std::string& lemma) const
{
    return find_upper(lemma);
};

bool CLemmaList::has_lemma_with_poses(part_of_speech_mask_t poses, const std::string& lemma) const
{
    if (!(m_Poses & poses))
        return false;

    return find_upper(lemma);
};

void CLemmaList::read_from_file(std::string path)
{
    std::ifstream inp(path.c_str());
    if (!inp.is_open())
    {
        throw CExpc("Can't open file \'%s\'.", path.c_str());
    }

    std::string s;
    while (std::getline(inp, s))
    {
        int i = s.find("//");
        if (i != std::string::npos)
            s.erase(i);
        Trim(s);
        if (!s.empty())
        {
            add_lemma(s);
        }
    };
}

bool CLemmaList::is_empty_list() const
{
    return m_WordDict.empty();
}