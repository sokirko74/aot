// PmiAutomGen PAIRS_TSV_GZ OUT_AUTOMAT: the automaton of LexAssocPMI (Source/seman/SemanLib/lex_assoc_format.h) from
// the table of Dicts/SemanPMI (make_table.py: "N total", "H head count", "D prep dep count", "P head prep dep count")

#include "seman/SemanLib/lex_assoc_format.h"
#include "nlp_base/lemmatizer_base_lib/MorphAutomBuilder.h"
#include <zlib.h>
#include <cstdlib>
#include <iostream>
#include <unordered_map>
#include <vector>

static std::vector<std::string> Split(const char* line)
{
    std::vector<std::string> f(1);
    for (const char* c = line; *c && *c != '\n' && *c != '\r'; c++)
        if (*c == '\t')
            f.emplace_back();
        else
            f.back().push_back(*c);
    return f;
}

int main(int argc, const char* argv[])
{
    if (argc != 3)
    {
        std::cerr << "usage: PmiAutomGen PAIRS_TSV_GZ OUT_AUTOMAT\n";
        return 1;
    }
    try
    {
        using namespace LexAssocFormat;
        CMorphAutomatBuilder B(Language, MorphAnnotChar);
        gzFile inp = gzopen(argv[1], "rb");
        if (!inp)
        {
            std::cerr << "cannot open " << argv[1] << "\n";
            return 1;
        }
        gzbuffer(inp, 1 << 20);
        double N = 0;
        std::unordered_map<std::string, double> heads, deps;
        struct Pair
        {
            std::string head, dep;
            double count;
        };
        std::vector<Pair> pairs;
        std::vector<std::string> keys;
        size_t skipped = 0;
        char buf[1024];
        while (gzgets(inp, buf, sizeof(buf)))
        {
            auto f = Split(buf);
            if (f[0] == "N" && f.size() == 2)
            {
                N = atof(f[1].c_str());
                continue;
            }
            std::string h, p, d;
            bool ok = true;
            if (f[0] == "H" && f.size() == 3)
            {
                ok = EncodeLemma(B, f[1], h);
                if (ok)
                {
                    heads[h] = atof(f[2].c_str());
                    keys.push_back(h + (char)MorphAnnotChar + B.EncodeIntToAlphabet(CountToValue(heads[h])));
                }
            }
            else if (f[0] == "D" && f.size() == 4)
            {
                ok = (f[1].empty() || EncodeLemma(B, f[1], p)) && EncodeLemma(B, f[2], d);
                if (ok)
                {
                    std::string key = p + FieldSep + d;
                    deps[key] = atof(f[3].c_str());
                    keys.push_back(DepMark + key + (char)MorphAnnotChar +
                                   B.EncodeIntToAlphabet(CountToValue(deps[key])));
                }
            }
            else if (f[0] == "P" && f.size() == 5)
            {
                ok = EncodeLemma(B, f[1], h) && (f[2].empty() || EncodeLemma(B, f[2], p)) &&
                     EncodeLemma(B, f[3], d);
                if (ok)
                    pairs.push_back({h, p + FieldSep + d, atof(f[4].c_str())});
            }
            if (!ok)
                skipped++;
        }
        gzclose(inp);
        if (N == 0)
        {
            std::cerr << "no line N in " << argv[1] << "\n";
            return 1;
        }
        // the level of a pair by the exact counts (the marginals are in the table before the pairs)
        for (const auto& P : pairs)
        {
            auto h = heads.find(P.head);
            auto d = deps.find(P.dep);
            if (h == heads.end() || d == deps.end())
            {
                skipped++;
                continue;
            }
            uint32_t level = PmiToLevel(GetPmi(P.count, h->second, d->second, N));
            keys.push_back(P.head + FieldSep + P.dep + (char)MorphAnnotChar + B.EncodeIntToAlphabet(level));
        }
        // N is the key "" ("+v" from the root)
        keys.push_back(std::string(1, (char)MorphAnnotChar) + B.EncodeIntToAlphabet(CountToValue(N)));
        std::sort(keys.begin(), keys.end());
        B.InitTrie();
        for (const auto& k : keys)
            B.AddStringDaciuk(k);
        B.ClearRegister();
        B.ConvertBuildRelationsToRelations();
        B.Save(argv[2]);
        std::cerr << keys.size() << " keys, " << skipped << " skipped (not in the alphabet)\n";
    }
    catch (CExpc& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
