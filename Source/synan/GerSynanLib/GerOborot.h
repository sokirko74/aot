// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Syntax Analysis (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Igor Nozhov, Alexey Sokirko

#pragma once

#include "../SynCommonLib/oborot.h"

class CGerOborDic : public COborDic
{
public:
    CGerOborDic(const CSyntaxOpt* Opt);

protected:
    bool ReadOborDic(const CDictionary* piOborDic);
};

