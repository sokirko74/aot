#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "WordPieceTokenizer.h"

// The neural disambiguation (nn/ of the RNC corpus alignment, exported by nn/export_onnx.py): a BERT encoder gives a
// vector of every word (its first subtoken), a candidate reading of aot (lemma, part of speech, grammems of the form)
// is the sum of the embeddings of its lemma and its features, the score is the dot product.
// Built only with ONNX Runtime (USE_ONNXRUNTIME), otherwise Load throws.
class CNeuralTagger {
public:
    struct CCandidate {
        std::string m_Lemma;  // upper case, Ё -> Е
        std::string m_Pos;
        std::vector<std::string> m_Grammems;
    };

    CNeuralTagger();
    ~CNeuralTagger();

    // dir: encoder.onnx, vocab.txt, lemmas.txt, feats.txt, lemma_emb.bin, feat_emb.bin, model.json
    void Load(const std::string& dir, int threads = 1);

    // scores[i][k]: the score of the candidate k of words[i] (empty if the word has no candidates or was truncated)
    std::vector<std::vector<float>> Score(const std::vector<std::string>& words,
                                          const std::vector<std::vector<CCandidate>>& cands) const;

private:
    struct CImpl;
    std::unique_ptr<CImpl> m_pImpl;
    CWordPieceTokenizer m_Tokenizer;
    std::unordered_map<std::string, int> m_Lemmas, m_Feats;
    std::vector<float> m_LemmaEmb, m_FeatEmb;
    size_t m_Dim = 0, m_MaxSubtokens = 256;
};
