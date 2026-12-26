#include "dict_type.h"

bool IsThesRoss(DictTypeEnum dict_type)
{
    return dict_type == ThesRoss;
};

EThesType GetThesDomainByRossTitle(const std::string& title)
{
    const std::string model_prefix = "@ModelId";
    long id = 0;
    int base = 1000000;
    if (title.rfind(model_prefix, 0) == 0)
    {
        id = atol(title.c_str() + model_prefix.length());
        base = 1000;
    }
    else
        id = atol(title.c_str());
    long domain = id / base;
    if (domain < 1 || domain > NoneThes)
        throw CExpc("bad thesaurus ROSS title " + title);
    return (EThesType)(domain - 1);
};

extern MorphLanguageEnum GetDictLanguage(DictTypeEnum dict_type)
{
    switch (dict_type)
    {
    case Ross:
    case TimeRoss:
    case OborRoss:
    case CollocRoss:
        return morphRussian;

    case Aoss:
    case EngCollocRoss:
    case EngObor:
        return morphEnglish;
    }
    return morphUnknown;
}

static std::string GetThesRossPath()
{
    return GetRegistryString("Software\\Dialing\\RML_THES\\DictPath") + "/Ross";
}

const char g_strRegEngRossDicPath[] = "Software\\Dialing\\Aross\\DictPath";
const char g_strRegRusRossDicPath[] = "Software\\Dialing\\Ross\\DictPath";
const char g_strRegRusTimeRossDicPath[] = "Software\\Dialing\\TimeRoss\\DictPath";
const char g_strRegEngCollocsDicPath[] = "Software\\Dialing\\EngCollocs\\DictPath";
const char g_strRegRusCollocsDicPath[] = "Software\\Dialing\\Collocs\\DictPath";
const char g_strRegEngOborDicPath[] = "Software\\Dialing\\EngObor\\DictPath";
const char g_strRegRusOborDicPath[] = "Software\\Dialing\\Obor\\DictPath";

std::string GetRossPath(DictTypeEnum dict_type)
{
    if (IsThesRoss(dict_type))
        return GetThesRossPath();
    else
    {
        switch (dict_type)
        {
        case Ross:
            return GetRegistryString(g_strRegRusRossDicPath);
            ;
        case TimeRoss:
            return GetRegistryString(g_strRegRusTimeRossDicPath);
        case OborRoss:
            return GetRegistryString(g_strRegRusOborDicPath);
        case CollocRoss:
            return GetRegistryString(g_strRegRusCollocsDicPath);
        case Aoss:
            return GetRegistryString(g_strRegEngRossDicPath);
        case EngCollocRoss:
            return GetRegistryString(g_strRegEngCollocsDicPath);
        case EngObor:
            return GetRegistryString(g_strRegEngOborDicPath);
        }
    };

    throw CExpc("Unknown Ross");
}
