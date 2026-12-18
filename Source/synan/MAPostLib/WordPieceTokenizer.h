#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// The tokenizer of BERT (BertTokenizer of HuggingFace, do_lower_case=false) for the words of a sentence that are
// already split (is_split_into_words=True): a word is cleaned (control characters removed), split by whitespace, by
// punctuation and by CJK characters, every piece goes to the greedy longest-match WordPiece.
class CWordPieceTokenizer
{
    std::unordered_map<std::string, int64_t> m_Vocab;
    std::vector<int64_t> WordPiece(const std::u32string& piece) const;

public:
    int64_t m_Cls = -1, m_Sep = -1, m_Unk = -1, m_Pad = -1;

    void Load(const std::string& vocab_path);

    // [CLS] subtokens of words [SEP], at most max_length ids; first[i] = the index of the first subtoken of words[i]
    // or -1 (an empty word or a truncated one)
    std::vector<int64_t> Encode(const std::vector<std::string>& words, size_t max_length,
                                std::vector<int>& first) const;

    // the pieces before the WordPiece (for the tests)
    static std::vector<std::u32string> BasicTokenize(const std::string& word);
};
