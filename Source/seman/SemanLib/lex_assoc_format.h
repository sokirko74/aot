#pragma once
// The keys and the values of the LexAssocPMI automaton (Dicts/SemanPMI/pmi_pairs.automat), shared by its builder
// (Source/dicts/PmiAutomGen) and its reader (lex_assoc.cpp). The automaton is a CMorphAutomat of the alphabet of
// morphFioDisclosures (Russian upper-case letters, '-', '_', '.') in the single-byte encoding:
//   "HEAD+v"             the count of a head, v = round(20 * ln(count))
//   ".PREP_DEP+v"        the count of a dependent with its preposition (PREP may be empty)
//   "HEAD_PREP_DEP+v"    a pair: the level of its PMI, v = 0..PmiLevels, PMI = -3 + v * 6 / PmiLevels
// A lemma that is not in the alphabet or has '_' or '.' is not in the automaton (Latin, digits: 400 of 4.4M keys).

#include "nlp_base/lemmatizer_base_lib/single_byte_encoding.h"
#include "nlp_base/lemmatizer_base_lib/MorphAutomat.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace LexAssocFormat
{
const MorphLanguageEnum Language = morphFioDisclosures;
const char FieldSep = '_';
const char DepMark = '.';
// 10 steps of 0.6 over [-3, 3]: dev2 and dev1 F1 unchanged against the exact PMI (2026-12-29)
const int PmiLevels = 10;

// the lemma in the single-byte encoding, false if it cannot be a field of a key
inline bool EncodeLemma(const CABCEncoder& E, const std::string& utf8, std::string& s8)
{
    if (!convert_from_utf8_strict(utf8, Language, s8))
        return false;
    // the prepositions of the table are lower-case ("в")
    RmlMakeUpper(s8, morphRussian);
    for (char c : s8)
        if (c == FieldSep || c == DepMark || E.m_Alphabet2CodeWithoutAnnotator[(BYTE)c] == -1)
            return false;
    return true;
}

inline uint32_t CountToValue(double count) { return (uint32_t)std::lround(20.0 * std::log(std::max(1.0, count))); }
inline double ValueToCount(uint32_t v) { return std::exp(v / 20.0); }

inline uint32_t PmiToLevel(double pmi)
{
    double step = 6.0 / PmiLevels;
    return (uint32_t)std::lround((std::max(-3.0, std::min(3.0, pmi)) + 3.0) / step);
}
inline double LevelToPmi(uint32_t v) { return -3.0 + v * 6.0 / PmiLevels; }

// the PMI of a pair seen count times (0 if unseen), smoothed by the expected count; a positive association needs
// 5 pairs: "политика метрополий" (3 times, +1.8) took "метрополий" from the nearest conjunct "культуру" (0 times)
inline double GetPmi(double count, double head_count, double dep_count, double N)
{
    double E = head_count * dep_count / N;
    double pmi = std::log((count + 0.5) / (E + 0.5));
    if (pmi > 0 && count < 5)
        pmi = 0;
    return pmi;
}
} // namespace LexAssocFormat
