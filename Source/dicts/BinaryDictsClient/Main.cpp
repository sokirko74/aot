#include "nlp_base/common/utilit.h"
#include "nlp_base/lemmatizer_base_lib/MorphanHolder.h"
#include "nlp_base/dicts/StructDictLib/StructDictConsts.h"
#include "dicts/BinaryDictsLib/AspPairDict.h"
#include "dicts/BinaryDictsLib/FreqDict.h"
#include "dicts/BinaryDictsLib/DerivDict.h"
#include "dicts/BinaryDictsLib/BinaryDictionary.h"
#include "dicts/BinaryDictsLib/SetOfWordPairs.h"

#include <iostream>
#include <ctime>

static CBinaryDictionary Dict;
CMorphanHolder RussianHolder, EnglishHolder;

const char g_strFreqCompPath[] = "Software\\Dialing\\EngRusFreqDict\\Comp";
const char g_strFreqFinPath[] = "Software\\Dialing\\EngRusFreqDict\\Fin";
const char g_strFreqHudPath[] = "Software\\Dialing\\EngRusFreqDict\\Hud";

CFreqDict HudFreq;
CFreqDict CompFreq;
CFreqDict FinFreq;

void string_to_id(const CMorphanHolder& Holder, const char* str, DwordVector& ids)
{
    bool is_capital = FirstLetterIsUpper(str);
    std::vector<CFormInfo> ParadigmCollection;
    if (!Holder.CreateParadigmCollection(false, str, is_capital, false, ParadigmCollection))
    {
        std::cerr << "Catch " << str << std::endl;
        return;
    }
    if (ParadigmCollection.empty())
        std::cerr << "No paradigm" << std::endl;

    for (auto& p : ParadigmCollection)
    {
        if (p.m_bFound)
        {
            ids.push_back(p.GetParadigmId());
        }
    }
}

int main()
{

    try
    {
        long tt;
        std::cout << "Please wait ..." << std::endl;
        tt = -clock();
        RussianHolder.LoadMorphology(morphRussian);
        EnglishHolder.LoadMorphology(morphEnglish);

        tt += clock();
        std::cout << "Loaded two lemmatizers at " << tt << " tiks" << std::endl; //"\r";

        //!!! Создаем и загружаем словарь
        tt = -clock();
        Dict.Load();

        //std::cerr << "Number of pairs in the dictionary: " << Dict.eng_vec.size() << std::endl;

        CompFreq.Load(GetRegistryString(g_strFreqCompPath));
        FinFreq.Load(GetRegistryString(g_strFreqFinPath));
        HudFreq.Load(GetRegistryString(g_strFreqHudPath));
        tt += clock();
        std::cout << "Loaded Dictionary at " << tt << " ticks" << std::endl;
    }
    catch (CExpc e)
    {
        std::cerr << "An error occured" << e.what() << std::endl;
        return 1;
    }
    catch (...)
    {
        std::cerr << "An error occured" << std::endl;
        return 1;
    }

    bool Direct = false;
    while (true)
    {
        std::cout << ">> ";
        int i;
        std::string alt;
        std::cin >> alt;
        if (!std::cin)
            break;
        if (alt == "-quit")
            break;
        if (alt == "")
            break;

        if ((unsigned char)alt[0] < 128) // an ASCII word is English, a utf-8 word is Russian
            Direct = true;
        else
        {
            Direct = false;
        }
        {
            std::string s(alt);
            size_t slash = s.find('/');
            if (slash >= 0 && slash < s.size())
            {
                std::string eng = s.substr(0, slash);
                std::string rus = s.substr(slash + 1, s.size());
                DwordVector e = EnglishHolder.GetLemmaIds(eng);
                DwordVector r = RussianHolder.GetLemmaIds(rus);
                for (int i = 0; i < e.size(); i++)
                    for (int j = 0; j < r.size(); j++)
                    {
                        if (Dict.HavePair(e[i], r[j]))
                        {
                            std::cout << "Found: " << e[i] << " " << r[j] << std::endl;
                            std::cout << CompFreq.GetFreq(e[i], r[j]) << " ";
                            std::cout << FinFreq.GetFreq(e[i], r[j]) << " ";
                            std::cout << HudFreq.GetFreq(e[i], r[j]) << std::endl;
                        }
                    }
                continue;
            }
        }

        DwordVector ids;
        const CMorphanHolder& Holder = (Direct ? EnglishHolder : RussianHolder);
        const CMorphanHolder& TransHolder = (Direct ? RussianHolder : EnglishHolder);
        string_to_id(Holder, alt.c_str(), ids);

        for (i = 0; i < ids.size(); i++)
        {
            int j;
            std::string code;
            CFormInfo FormInfo;
            if (Holder.m_pLemmatizer->CreateParadigmFromID(ids[i], FormInfo))
            {
                code += FormInfo.GetWordForm(0);
                code += " ";
                code += FormInfo.GetAncode(0); // ancodes are ASCII
                std::cout << code << std::endl;
            }

            //!!! получаем набор пар
            CSetOfWordPairs pairs = Direct ? Dict.TranslateDirect(ids[i]) : Dict.TranslateIndirect(ids[i]);
            //!!! число пар
            int count = pairs.get_Count();
            if (count == 0)
                std::cerr << "No entry" << std::endl;

            for (j = 0; j < count; j++)
            {
                //!!! получаем перевод
                long to_id = pairs.GetId(j);
                std::string to = TransHolder.id_to_string(to_id);

                CFormInfo TransFormInfo;
                if (TransHolder.m_pLemmatizer->CreateParadigmFromID(to_id, TransFormInfo))
                {
                    std::string code = TransFormInfo.GetAncode(0);
                    std::cout << (j + 1) << ") " << to << " " << code << " ";
                    ;
                }

                {
                    long id1 = ids[i];
                    long id2 = to_id;
                    if (!Direct)
                        std::swap(id1, id2);
                    std::cout << " (";
                    std::cout << CompFreq.GetFreq(id1, id2) << " ";
                    std::cout << FinFreq.GetFreq(id1, id2) << " ";
                    std::cout << HudFreq.GetFreq(id1, id2) << ") ";
                }

                std::cout << " --";
                std::cout << std::endl;
            }
            std::cout << std::endl;
        }
    }
}
