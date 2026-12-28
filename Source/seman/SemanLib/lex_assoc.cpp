#include "lex_assoc.h"
#include "nlp_base/common/utilit.h"
#include <zlib.h>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <vector>

bool CLexAssoc::Load(const std::string& path)
{
    gzFile inp = gzopen(path.c_str(), "rb"); // reads a plain text file too
    if (!inp)
        return false;
    std::string line;
    std::vector<std::string> f;
    char buf[1024];
    while (gzgets(inp, buf, sizeof(buf)))
    {
        line = buf;
        if (!line.empty() && line.back() == '\n')
            line.pop_back();
        if (line.empty())
            continue;
        f.clear();
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, '\t'))
            f.push_back(item);
        if (f[0] == "N")
            m_N = atof(f[1].c_str());
        else if (f[0] == "H")
            m_Heads[f[1]] = atoi(f[2].c_str());
        else if (f[0] == "D")
            m_Deps[f[1] + "|" + f[2]] = atoi(f[3].c_str());
        else if (f[0] == "P")
            m_Pairs[f[1] + "|" + f[2] + "|" + f[3]] = atoi(f[4].c_str());
    }
    gzclose(inp);
    return m_N > 0;
}

bool CLexAssoc::GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi,
                       uint32_t& count) const
{
    auto h = m_Heads.find(head);
    auto d = m_Deps.find(prep + "|" + dep);
    if (h == m_Heads.end() || d == m_Deps.end())
        return false;
    auto p = m_Pairs.find(head + "|" + prep + "|" + dep);
    count = (p == m_Pairs.end()) ? 0 : p->second;
    // the smoothing by the expected count: an unseen pair of rare words is not positive
    double E = (double)h->second * d->second / m_N;
    pmi = log((count + 0.5) / (E + 0.5));
    return true;
}

const CLexAssoc* CLexAssoc::GetInstance()
{
    static CLexAssoc* Instance = nullptr;
    static bool bTried = false;
    if (!bTried)
    {
        bTried = true;
        // RML_SEMAN_PMI of Bin/rml.ini ($RML/Dicts/SemanPMI/pmi_pairs.tsv.gz), an environment variable RML_SEMAN_PMI
        // overrides it, an empty one switches the association off
        std::string path;
        if (const char* env = getenv("RML_SEMAN_PMI"))
            path = env;
        else if (CanGetRegistryString("RML_SEMAN_PMI"))
            path = GetRegistryString("RML_SEMAN_PMI");
        if (!path.empty())
        {
            Instance = new CLexAssoc;
            if (!Instance->Load(path))
            {
                delete Instance;
                Instance = nullptr;
            }

        }
    }
    return Instance;
}
