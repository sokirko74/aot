#include "syn_realization.h"

void CSynRealization::SetEmpty()
{
    m_Preps.clear();
    m_Conj.m_UnitNo = ErrUnitNo;
    m_Grammems = 0;
    m_Other = "";
    m_Cortege = TCortege();
};

// проверяет, приписан ли узлу предлог PrepNo
bool CSynRealization::HasThePrep(uint16_t UnitNo) const
{
    for (const auto& prep : m_Preps)
        if (prep.m_UnitNo == UnitNo)
            return true;

    return false;
};
