// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Thesaurus Browser (www.aot.ru)
// ==========  Copyright by Alexey Sokirko (2000-2002)

#include "StdRmlThes.h"
#include "Thesaurus.h"

int CThesaurus::GetModelNoByModelId(long ModelId) const
{
    std::vector<CInnerModel>::const_iterator It = lower_bound(m_Models.begin(), m_Models.end(), CInnerModel(ModelId));
    if ((It != m_Models.end()) && (It->m_ModelId == ModelId))
        return It - m_Models.begin();
    return -1;
};

struct IsLessByTerminId
{
    bool operator()(const CInnerTermin& _T, const int& TerminId) const { return _T.m_TerminId < TerminId; };
    bool operator()(const int& TerminId, const CInnerTermin& _T) const { return TerminId < _T.m_TerminId; };
    bool operator()(const CInnerTermin& _T1, const CInnerTermin& _T2) const { return _T1.m_TerminId < _T2.m_TerminId; };
};

int CThesaurus::GetTerminNoByTextEntryId(long TextEntryId) const
{
    std::vector<CInnerTermin>::const_iterator It =
        lower_bound(m_Termins.begin(), m_Termins.end(), TextEntryId, IsLessByTerminId());
    if ((It != m_Termins.end()) && (TextEntryId == It->m_TerminId))
        return It - m_Termins.begin();
    return -1;
};

EThesType GetThesTypeByDomainStr(const std::string& s)
{
    if (s == "LOC")
        return LocThes;
    if (s == "FIN")
        return FinThes;
    if (s == "COMP")
        return CompThes;
    if (s == "OMNI")
        return OmniThes;
    return NoneThes;
}

bool CThesaurus::LoadTermins(std::string FileName)
{
    m_Termins.clear();
    FILE* fp = fopen(FileName.c_str(), "r");
    if (!fp)
        return false;
    char buff[2000];
    if (!fgets(buff, 2000, fp))
    {
        fclose(fp);
        return false;
    };
    std::string Header = buff;
    Trim(Header);
    if (Header != "TextEntryId;TextEntryStr;FreqCollocTypeId;AbbrForm;SynonymsCount;Domain;")
    {
        fclose(fp);
        return false;
    };

    while (fgets(buff, 2000, fp))
    {
        int i = 0;
        CInnerTermin T;
        for (char* s = strtok(buff, FieldDelimiter); s; s = strtok(0, FieldDelimiter))
        {
            size_t len = strlen(s);
            if (s[0] == '"')
            {
                if (s[len - 1] != '"')
                {
                    return false;
                    fclose(fp);
                }
                s[len - 1] = ' ';
                s++;
            };
            if (i == 0)
                T.m_TerminId = atoi(s);
            else if (i == 1)
            {
                T.m_TerminStr = s;
                Trim(T.m_TerminStr);
            }
            else if (i == 2)
                T.m_ModelNo = GetModelNoByModelId(atoi(s));
            else if (i == 3)
            {
                T.m_AbbrForm = s;
                Trim(T.m_AbbrForm);
            }
            else if (i == 5)
            {
                std::string d = s;
                Trim(d);
                T.m_Domain = GetThesTypeByDomainStr(d);
                if (T.m_Domain == NoneThes)
                {
                    fclose(fp);
                    throw CExpc("bad domain %s in %s", d.c_str(), FileName.c_str());
                }
            }
            i++;
        }
        m_Termins.push_back(T);
    };

    for (long i = 0; i < m_Termins.size(); i++)
        if (!m_Termins[i].m_AbbrForm.empty() && m_Termins[i].m_AbbrForm != "0")
        {
            if (m_AbbrForms2TerminNo.find(m_Termins[i].m_AbbrForm) != m_AbbrForms2TerminNo.end())
                throw CExpc("an abbreviation of two termins: " + m_Termins[i].m_AbbrForm);
            m_AbbrForms2TerminNo[m_Termins[i].m_AbbrForm] = i;
        }

    fclose(fp);

    return true;
};
