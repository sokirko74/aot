#include "WordPieceTokenizer.h"

#include <fstream>
#include <stdexcept>

namespace
{

std::u32string decode_utf8(const std::string& s)
{
    std::u32string r;
    for (size_t i = 0; i < s.size();)
    {
        unsigned char c = s[i];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (n == 0 || i + n > s.size())
        {
            r.push_back(0xFFFD);
            i++;
            continue;
        }
        char32_t cp = n == 1 ? c : n == 2 ? (c & 0x1F) : n == 3 ? (c & 0x0F) : (c & 0x07);
        bool ok = true;
        for (int k = 1; k < n; k++)
        {
            unsigned char d = s[i + k];
            if ((d & 0xC0) != 0x80)
            {
                ok = false;
                break;
            }
            cp = (cp << 6) | (d & 0x3F);
        }
        if (!ok)
        {
            r.push_back(0xFFFD);
            i++;
            continue;
        }
        r.push_back(cp);
        i += n;
    }
    return r;
}

void append_utf8(std::string& r, char32_t cp)
{
    if (cp < 0x80)
    {
        r += (char)cp;
    }
    else if (cp < 0x800)
    {
        r += (char)(0xC0 | (cp >> 6));
        r += (char)(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000)
    {
        r += (char)(0xE0 | (cp >> 12));
        r += (char)(0x80 | ((cp >> 6) & 0x3F));
        r += (char)(0x80 | (cp & 0x3F));
    }
    else
    {
        r += (char)(0xF0 | (cp >> 18));
        r += (char)(0x80 | ((cp >> 12) & 0x3F));
        r += (char)(0x80 | ((cp >> 6) & 0x3F));
        r += (char)(0x80 | (cp & 0x3F));
    }
}

bool in_ranges(char32_t c, const char32_t (*ranges)[2], size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (c >= ranges[i][0] && c <= ranges[i][1])
            return true;
    return false;
}

// unicodedata.category(c) == "Zs" or \t \n \r (_is_whitespace of BERT)
bool is_whitespace(char32_t c)
{
    static const char32_t zs[][2] = {{0x20, 0x20},     {0xA0, 0xA0},     {0x1680, 0x1680}, {0x2000, 0x200A},
                                     {0x202F, 0x202F}, {0x205F, 0x205F}, {0x3000, 0x3000}};
    return c == '\t' || c == '\n' || c == '\r' || in_ranges(c, zs, sizeof(zs) / sizeof(zs[0]));
}

// the categories Cc, Cf (_is_control of BERT), except \t \n \r
bool is_control(char32_t c)
{
    if (c == '\t' || c == '\n' || c == '\r')
        return false;
    static const char32_t cc_cf[][2] = {{0x00, 0x1F},       {0x7F, 0x9F},       {0xAD, 0xAD},       {0x600, 0x605},
                                        {0x61C, 0x61C},     {0x6DD, 0x6DD},     {0x70F, 0x70F},     {0x890, 0x891},
                                        {0x8E2, 0x8E2},     {0x180E, 0x180E},   {0x200B, 0x200F},   {0x202A, 0x202E},
                                        {0x2060, 0x2064},   {0x2066, 0x206F},   {0xFEFF, 0xFEFF},   {0xFFF9, 0xFFFB},
                                        {0x110BD, 0x110BD}, {0x110CD, 0x110CD}, {0x13430, 0x1343F}, {0x1BCA0, 0x1BCA3},
                                        {0x1D173, 0x1D17A}, {0xE0001, 0xE0001}, {0xE0020, 0xE007F}};
    return in_ranges(c, cc_cf, sizeof(cc_cf) / sizeof(cc_cf[0]));
}

// ASCII non-alphanumeric symbols or the Unicode categories P* (_is_punctuation of BERT)
bool is_punctuation(char32_t c)
{
    if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126))
        return true;
    static const char32_t p[][2] = {
        {0xA1, 0xA1},     {0xA7, 0xA7},     {0xAB, 0xAB},     {0xB6, 0xB7},     {0xBB, 0xBB},     {0xBF, 0xBF},
        {0x37E, 0x37E},   {0x387, 0x387},   {0x55A, 0x55F},   {0x589, 0x58A},   {0x5BE, 0x5BE},   {0x5C0, 0x5C0},
        {0x5C3, 0x5C3},   {0x5C6, 0x5C6},   {0x5F3, 0x5F4},   {0x609, 0x60A},   {0x60C, 0x60D},   {0x61B, 0x61B},
        {0x61D, 0x61F},   {0x66A, 0x66D},   {0x6D4, 0x6D4},   {0x700, 0x70D},   {0x964, 0x965},   {0x970, 0x970},
        {0xE4F, 0xE4F},   {0xE5A, 0xE5B},   {0x10FB, 0x10FB}, {0x1400, 0x1400}, {0x166E, 0x166E}, {0x169B, 0x169C},
        {0x16EB, 0x16ED}, {0x2010, 0x2027}, {0x2030, 0x2043}, {0x2045, 0x2051}, {0x2053, 0x205E}, {0x207D, 0x207E},
        {0x208D, 0x208E}, {0x2308, 0x230B}, {0x2329, 0x232A}, {0x2768, 0x2775}, {0x27C5, 0x27C6}, {0x27E6, 0x27EF},
        {0x2983, 0x2998}, {0x29D8, 0x29DB}, {0x29FC, 0x29FD}, {0x2CF9, 0x2CFC}, {0x2CFE, 0x2CFF}, {0x2D70, 0x2D70},
        {0x2E00, 0x2E2E}, {0x2E30, 0x2E4F}, {0x2E52, 0x2E5D}, {0x3001, 0x3003}, {0x3008, 0x3011}, {0x3014, 0x301F},
        {0x3030, 0x3030}, {0x303D, 0x303D}, {0x30A0, 0x30A0}, {0x30FB, 0x30FB}, {0xFD3E, 0xFD3F}, {0xFE10, 0xFE19},
        {0xFE30, 0xFE52}, {0xFE54, 0xFE61}, {0xFE63, 0xFE63}, {0xFE68, 0xFE68}, {0xFE6A, 0xFE6B}, {0xFF01, 0xFF03},
        {0xFF05, 0xFF0A}, {0xFF0C, 0xFF0F}, {0xFF1A, 0xFF1B}, {0xFF1F, 0xFF20}, {0xFF3B, 0xFF3D}, {0xFF3F, 0xFF3F},
        {0xFF5B, 0xFF5B}, {0xFF5D, 0xFF5D}, {0xFF5F, 0xFF65}};
    return in_ranges(c, p, sizeof(p) / sizeof(p[0]));
}

// _is_chinese_char of BERT
bool is_cjk(char32_t c)
{
    static const char32_t r[][2] = {{0x4E00, 0x9FFF},   {0x3400, 0x4DBF},   {0x20000, 0x2A6DF}, {0x2A700, 0x2B73F},
                                    {0x2B740, 0x2B81F}, {0x2B820, 0x2CEAF}, {0xF900, 0xFAFF},   {0x2F800, 0x2FA1F}};
    return in_ranges(c, r, sizeof(r) / sizeof(r[0]));
}

} // namespace

void CWordPieceTokenizer::Load(const std::string& vocab_path)
{
    std::ifstream inp(vocab_path);
    if (!inp)
        throw std::runtime_error("cannot open " + vocab_path);
    std::string line;
    int64_t id = 0;
    while (std::getline(inp, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        m_Vocab.emplace(line, id++);
    }
    auto get = [this](const char* t) {
        auto it = m_Vocab.find(t);
        if (it == m_Vocab.end())
            throw std::runtime_error(std::string("no special token ") + t);
        return it->second;
    };
    m_Cls = get("[CLS]");
    m_Sep = get("[SEP]");
    m_Unk = get("[UNK]");
    m_Pad = get("[PAD]");
}

std::vector<std::u32string> CWordPieceTokenizer::BasicTokenize(const std::string& word)
{
    std::vector<std::u32string> pieces;
    std::u32string cur;
    auto flush = [&]() {
        if (!cur.empty())
            pieces.push_back(cur);
        cur.clear();
    };
    for (char32_t c : decode_utf8(word))
    {
        if (c == 0 || c == 0xFFFD || is_control(c))
            continue;
        if (is_whitespace(c))
        {
            flush();
        }
        else if (is_punctuation(c) || is_cjk(c))
        {
            flush();
            pieces.push_back(std::u32string(1, c));
        }
        else
        {
            cur.push_back(c);
        }
    }
    flush();
    return pieces;
}

std::vector<int64_t> CWordPieceTokenizer::WordPiece(const std::u32string& piece) const
{
    if (piece.size() > 100)
        return {m_Unk};
    std::vector<int64_t> ids;
    size_t start = 0;
    while (start < piece.size())
    {
        size_t end = piece.size();
        int64_t found = -1;
        while (start < end)
        {
            std::string s = start > 0 ? "##" : "";
            for (size_t i = start; i < end; i++)
                append_utf8(s, piece[i]);
            auto it = m_Vocab.find(s);
            if (it != m_Vocab.end())
            {
                found = it->second;
                break;
            }
            end--;
        }
        if (found < 0)
            return {m_Unk};
        ids.push_back(found);
        start = end;
    }
    return ids;
}

std::vector<int64_t> CWordPieceTokenizer::Encode(const std::vector<std::string>& words, size_t max_length,
                                                 std::vector<int>& first) const
{
    std::vector<int64_t> ids{m_Cls};
    first.assign(words.size(), -1);
    for (size_t w = 0; w < words.size(); w++)
    {
        for (auto& piece : BasicTokenize(words[w]))
        {
            for (int64_t id : WordPiece(piece))
            {
                if (ids.size() + 1 >= max_length)
                    goto done;
                if (first[w] < 0)
                    first[w] = (int)ids.size();
                ids.push_back(id);
            }
        }
    }
done:
    ids.push_back(m_Sep);
    return ids;
}
