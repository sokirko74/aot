#pragma once

#include "../SynCommonLib/ThesaurusForSyntax.h"

class CGerThesaurusForSyntax : public CThesaurusForSyntax
{
public:
    CGerThesaurusForSyntax(const CSyntaxOpt* Opt);

protected:
    void AssignMainGroupsToModel(CGroups& model, const CInnerModel& piModel);
};

