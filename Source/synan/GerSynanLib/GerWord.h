// ==========  This file is under  LGPL, the GNU Lesser General Public License
// ==========  Dialing Syntax Analysis (www.aot.ru)
// ==========  Copyright by Dmitry Pankratov, Igor Nozhov, Alexey Sokirko

#pragma once

#include "GerSynan.h"
#include "../SynCommonLib/Word.h"

extern bool is_article_for_weak_declination(const CSynHomonym& H);
extern bool is_article_for_mixed_declination(const CSynHomonym& H);
extern bool IsPrepositionArticle(const char* WordUpper, uint64_t& Grammems);

