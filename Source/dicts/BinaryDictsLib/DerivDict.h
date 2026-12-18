// BinaryDictionary.h : Declaration of the CBinaryDictionary

#ifndef __DERIVDIC_H_
#define __DERIVDIC_H_
#pragma warning(disable : 4786)
#pragma warning(disable : 4530)

#include "nlp_base/common/utilit.h"

/**
Этот класс -- хранилище бызы данных словаря словобразования.
Бинарный файл устроен так:
Сначала идет текстовая часть:
N  -- число
афикс1
...
афиксN
Потом стоит символ 0 и далее в бинарном виде идут тройки uint32_tов
id1 id2 index

id1 и id2 -- ParadigmId слов из пары. 
index -- индекс афикса.

*/

enum AFIX_KIND
{
    DERIV_SUFFIX = 0,
    DERIV_PREFIX = 1
};

class CDerivDictonary
{
    struct deriv_pair
    {
        uint32_t id1, id2;
        uint32_t index;
        deriv_pair(uint32_t a, uint32_t b, uint32_t i = 0) : id1(a), id2(b), index(i) {}
        struct Less1
        {
            bool operator()(const deriv_pair& p1, const deriv_pair& p2) const { return p1.id1 < p2.id1; }
        };
        struct Less2
        {
            bool operator()(const deriv_pair& p1, const deriv_pair& p2) const { return p1.id2 < p2.id2; }
        };
    };

    std::vector<deriv_pair> vec1, vec2;
    typedef std::vector<deriv_pair>::const_iterator Iter;
    StringVector pref; // prefixes or suffixes -- afix

    //! read the database
    bool LoadFromFile(FILE* fp);

public:
    const std::string& GetAffixStr(uint32_t index) const;

    bool Load(int TypeDict);
    //! find target by source. Return number of found targets.
    size_t SourceToTarget(uint32_t id, DwordVector& ids, DwordVector& afixes) const;
    //! find source by target. Return number of found sources.
    size_t TargetToSource(uint32_t id, DwordVector& ids, DwordVector& afixes) const;
    //! Number of afixes
    size_t AfixCount() const;
};

#endif
