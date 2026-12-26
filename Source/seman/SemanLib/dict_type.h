#pragma once

#include "nlp_base/common/utilit.h"

enum DictTypeEnum
{
    Ross = 0,
    // the ROSS of the thesaurus (Thes/Rus), the domain of an article is in its title
    ThesRoss = 1,
    CollocRoss = 2,
    TimeRoss = 3,
    OborRoss = 4,
    Aoss = 5,
    EngCollocRoss = 6,
    EngObor = 7,
    NoneRoss = 8
};

extern bool IsThesRoss(DictTypeEnum dict_type);
// the domain of a thesaurus ROSS article by its title: a text entry id DOMAIN*1000000+N or "@ModelId" DOMAIN*1000+N
// (DOMAIN: 1 = LocThes, 2 = FinThes, 3 = CompThes, 4 = OmniThes)
extern EThesType GetThesDomainByRossTitle(const std::string& title);
extern MorphLanguageEnum GetDictLanguage(DictTypeEnum dict_type);
extern std::string GetRossPath(DictTypeEnum dict_type);
