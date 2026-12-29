#include "lex_assoc.h"
#include "nlp_base/common/utilit.h"
#include <zlib.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>

// FNV-1a over the kind and the fields, a field ends with the byte 1 (no field has it)
static uint64_t HashKey(char kind, const char* f1, size_t n1, const char* f2 = nullptr, size_t n2 = 0,
                        const char* f3 = nullptr, size_t n3 = 0)
{
    uint64_t h = 14695981039346656037ULL;
    auto add = [&h](const char* s, size_t n) {
        for (size_t i = 0; i < n; i++)
            h = (h ^ (unsigned char)s[i]) * 1099511628211ULL;
        h = (h ^ 1) * 1099511628211ULL;
    };
    add(&kind, 1);
    add(f1, n1);
    if (f2)
        add(f2, n2);
    if (f3)
        add(f3, n3);
    return h;
}

bool CLexAssoc::Load(const std::string& path)
{
    gzFile inp = gzopen(path.c_str(), "rb"); // reads a plain text file too
    if (!inp)
        return false;
    gzbuffer(inp, 1 << 20);
    char buf[1024];
    const char* f[5];
    size_t n[5];
    while (gzgets(inp, buf, sizeof(buf)))
    {
        // the fields of "KIND TAB a TAB b ... TAB count"
        size_t k = 0;
        const char* start = buf;
        for (char* c = buf;; c++)
            if (*c == '\t' || *c == '\n' || *c == '\r' || *c == 0)
            {
                if (k < 5)
                {
                    f[k] = start;
                    n[k] = c - start;
                    k++;
                }
                if (*c != '\t')
                    break;
                start = c + 1;
            }
        if (k < 2 || n[0] != 1)
            continue;
        char kind = f[0][0];
        uint32_t count = (uint32_t)atoi(f[k - 1]);
        if (kind == 'N')
            m_N = atof(f[1]);
        else if (kind == 'H' && k == 3)
            m_Counts.emplace_back(HashKey('H', f[1], n[1]), count);
        else if (kind == 'D' && k == 4)
            m_Counts.emplace_back(HashKey('D', f[1], n[1], f[2], n[2]), count);
        else if (kind == 'P' && k == 5)
            m_Counts.emplace_back(HashKey('P', f[1], n[1], f[2], n[2], f[3], n[3]), count);
    }
    gzclose(inp);
    std::sort(m_Counts.begin(), m_Counts.end());
    return m_N > 0;
}

bool CLexAssoc::Find(uint64_t key, uint32_t& count) const
{
    auto it = std::lower_bound(m_Counts.begin(), m_Counts.end(), std::make_pair(key, (uint32_t)0));
    if (it == m_Counts.end() || it->first != key)
        return false;
    count = it->second;
    return true;
}

bool CLexAssoc::GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi,
                       uint32_t& count) const
{
    uint32_t ch, cd;
    if (!Find(HashKey('H', head.data(), head.size()), ch) ||
        !Find(HashKey('D', prep.data(), prep.size(), dep.data(), dep.size()), cd))
        return false;
    if (!Find(HashKey('P', head.data(), head.size(), prep.data(), prep.size(), dep.data(), dep.size()), count))
        count = 0;
    // the smoothing by the expected count: an unseen pair of rare words is not positive
    double E = (double)ch * cd / m_N;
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
