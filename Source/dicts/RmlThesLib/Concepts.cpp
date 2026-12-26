// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Thesaurus Browser (www.aot.ru)
// ==========  Copyright by Alexey Sokirko (2000-2002)
#include "StdRmlThes.h"
#include "Thesaurus.h"

const std::vector<thesaurus_concept_t>& CThesaurus::GetConceptIdsByConceptStr(const std::string& conceptStr) const
{
    static const std::vector<thesaurus_concept_t> empty;
    auto it = m_ConceptName2Id.find(conceptStr);
    if (it == m_ConceptName2Id.end())
    {
        return empty;
    }
    return it->second;
};

std::string CThesaurus::GetConceptStrById(const thesaurus_concept_t& id) const
{
    auto it = m_ConceptId2Name.find(id);
    if (it == m_ConceptId2Name.end())
    {
        return "";
    }
    return it->second;
};

bool CThesaurus::LoadConcepts(std::string FileName)
{
    m_ConceptId2Name.clear();
    m_ConceptName2Id.clear();
    std::ifstream inp(FileName);
    if (!inp.is_open())
    {
        return false;
    }
    std::string line;
    if (!std::getline(inp, line))
    {
        return false;
    }
    if (line != "ConceptId;ConceptStr;ShortComments;")
    {
        throw CExpc("bad header in %s", FileName.c_str());
    };

    while (std::getline(inp, line))
    {
        StringTokenizer tok(line.c_str(), FieldDelimiter);
        auto items = split_string(line, '#');
        if (items.size() < 2)
        {
            throw CExpc("bad columns number in %s", FileName.c_str());
        }
        auto conceptId = atoi(items[0].c_str());
        auto conceptStr = trim_quotes(items[1]);
        m_ConceptId2Name[conceptId] = conceptStr;
        m_ConceptName2Id[conceptStr].push_back(conceptId);
    };
    return true;
};
