#include "StdAfx.h"
#include "EngFormatCaller.h"

CEngFormatCaller::CEngFormatCaller(const CSyntaxOpt* Opt) : CFormatCaller(Opt)
{
    static const CFormatCallMap calls; // no rules yet
    m_pFormatCalls = &calls;
};

int CEngFormatCaller::GetRuleByGroupTypeForThesaurus(int GroupType) const
{
    return -1;
};

void CEngFormatCaller::AddAllRules()
{
    AddSimpleSimilarRules();
};

void CEngFormatCaller::AddSimpleSimilarRules() {

};
