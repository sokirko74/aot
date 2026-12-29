#include "lex_assoc.h"
#include "nlp_base/common/utilit.h"

bool CLexAssoc::Load(const std::string& path)
{
    try
    {
        m_Automat = std::make_unique<CMorphAutomat>(LexAssocFormat::Language, MorphAnnotChar);
        m_Automat->Load(path);
    }
    catch (CExpc& e)
    {
        ErrorMessage(Format("cannot load %s: %s", path.c_str(), e.what()));
        m_Automat.reset();
        return false;
    }
    uint32_t v;
    if (Find("", v))
        m_N = LexAssocFormat::ValueToCount(v);
    return m_N > 0;
}

bool CLexAssoc::Find(const std::string& key, uint32_t& value) const
{
    std::string r = m_Automat->GetFirstResult(key);
    if (r.empty())
        return false;
    value = m_Automat->DecodeFromAlphabet(r);
    return true;
}

bool CLexAssoc::GetPmi(const std::string& head, const std::string& prep, const std::string& dep, double& pmi) const
{
    using namespace LexAssocFormat;
    std::string h, p, d;
    if (!EncodeLemma(*m_Automat, head, h) || (!prep.empty() && !EncodeLemma(*m_Automat, prep, p)) ||
        !EncodeLemma(*m_Automat, dep, d))
        return false;
    std::string pd = p + FieldSep + d;
    uint32_t vh, vd, level;
    if (!Find(h, vh) || !Find(DepMark + pd, vd))
        return false;
    if (!Find(h + FieldSep + pd, level))
        // an unseen pair (or seen less than 3 times): the expected count of the marginals
        level = PmiToLevel(LexAssocFormat::GetPmi(0, ValueToCount(vh), ValueToCount(vd), m_N));
    pmi = LevelToPmi(level);
    return true;
}

const CLexAssoc* CLexAssoc::GetInstance()
{
    static CLexAssoc* Instance = nullptr;
    static bool bTried = false;
    if (!bTried)
    {
        bTried = true;
        // RML_SEMAN_PMI of Bin/rml.ini ($RML/Dicts/SemanPMI/pmi_pairs.automat), an environment variable RML_SEMAN_PMI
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
