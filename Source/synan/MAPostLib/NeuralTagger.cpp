#include "NeuralTagger.h"

#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>

#ifdef USE_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace {

std::unordered_map<std::string, int> read_list(const std::string& path) {
    std::ifstream inp(path);
    if (!inp)
        throw std::runtime_error("cannot open " + path);
    std::unordered_map<std::string, int> r;
    std::string line;
    int i = 0;
    while (std::getline(inp, line))
        r.emplace(line, i++);
    return r;
}

std::vector<float> read_floats(const std::string& path, size_t count) {
    std::ifstream inp(path, std::ios::binary);
    if (!inp)
        throw std::runtime_error("cannot open " + path);
    std::vector<float> r(count);
    inp.read(reinterpret_cast<char*>(r.data()), count * sizeof(float));
    if ((size_t)inp.gcount() != count * sizeof(float))
        throw std::runtime_error("bad size of " + path);
    return r;
}

size_t json_int(const std::string& json, const std::string& key) {
    std::smatch m;
    if (!std::regex_search(json, m, std::regex("\"" + key + "\"\\s*:\\s*(\\d+)")))
        throw std::runtime_error("no " + key + " in model.json");
    return std::stoul(m[1]);
}

}  // namespace


#ifdef USE_ONNXRUNTIME
struct CNeuralTagger::CImpl {
    Ort::Env m_Env{ORT_LOGGING_LEVEL_WARNING, "NeuralTagger"};
    std::unique_ptr<Ort::Session> m_Session;
};
#else
struct CNeuralTagger::CImpl {};
#endif

CNeuralTagger::CNeuralTagger() = default;
CNeuralTagger::~CNeuralTagger() = default;


void CNeuralTagger::Load(const std::string& dir, int threads) {
#ifndef USE_ONNXRUNTIME
    throw std::runtime_error("the neural tagger needs RML built with ONNX Runtime");
#else
    std::ifstream js(dir + "/model.json");
    if (!js)
        throw std::runtime_error("cannot open " + dir + "/model.json");
    std::stringstream ss;
    ss << js.rdbuf();
    m_Dim = json_int(ss.str(), "dim");
    m_MaxSubtokens = json_int(ss.str(), "max_subtokens");
    m_Tokenizer.Load(dir + "/vocab.txt");
    m_Lemmas = read_list(dir + "/lemmas.txt");
    m_Feats = read_list(dir + "/feats.txt");
    m_LemmaEmb = read_floats(dir + "/lemma_emb.bin", m_Lemmas.size() * m_Dim);
    m_FeatEmb = read_floats(dir + "/feat_emb.bin", m_Feats.size() * m_Dim);

    m_pImpl = std::make_unique<CImpl>();
    Ort::SessionOptions opts;
    opts.SetIntraOpNumThreads(threads);
    opts.SetInterOpNumThreads(1);
    opts.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    m_pImpl->m_Session = std::make_unique<Ort::Session>(m_pImpl->m_Env, (dir + "/encoder.onnx").c_str(), opts);
#endif
}


std::vector<std::vector<float>> CNeuralTagger::Score(const std::vector<std::string>& words,
                                                     const std::vector<std::vector<CCandidate>>& cands) const {
    std::vector<std::vector<float>> scores(words.size());
#ifdef USE_ONNXRUNTIME
    if (!m_pImpl || !m_pImpl->m_Session)
        throw std::runtime_error("the neural tagger is not loaded");
    std::vector<int> first;
    std::vector<int64_t> ids = m_Tokenizer.Encode(words, m_MaxSubtokens, first);
    std::vector<int64_t> mask(ids.size(), 1);
    std::vector<int64_t> shape{1, (int64_t)ids.size()};
    auto mem = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    Ort::Value inputs[] = {
        Ort::Value::CreateTensor<int64_t>(mem, ids.data(), ids.size(), shape.data(), shape.size()),
        Ort::Value::CreateTensor<int64_t>(mem, mask.data(), mask.size(), shape.data(), shape.size())};
    const char* in_names[] = {"input_ids", "attention_mask"};
    const char* out_names[] = {"word_vectors"};
    auto out = m_pImpl->m_Session->Run(Ort::RunOptions{nullptr}, in_names, inputs, 2, out_names, 1);
    const float* wv = out[0].GetTensorData<float>();

    std::vector<float> c(m_Dim);
    for (size_t i = 0; i < words.size(); i++) {
        if (first[i] < 0 || i >= cands.size() || cands[i].empty())
            continue;
        const float* w = wv + first[i] * m_Dim;
        for (auto& cand : cands[i]) {
            auto l = m_Lemmas.find(cand.m_Lemma);
            const float* le = m_LemmaEmb.data() + (l == m_Lemmas.end() ? 0 : l->second) * m_Dim;
            std::copy(le, le + m_Dim, c.begin());
            auto add = [&](const std::string& f) {
                auto it = m_Feats.find(f);
                if (it == m_Feats.end())
                    return;
                const float* fe = m_FeatEmb.data() + it->second * m_Dim;
                for (size_t d = 0; d < m_Dim; d++)
                    c[d] += fe[d];
            };
            add("P:" + cand.m_Pos);
            for (auto& g : cand.m_Grammems)
                add("G:" + g);
            float s = 0;
            for (size_t d = 0; d < m_Dim; d++)
                s += w[d] * c[d];
            scores[i].push_back(s);
        }
    }
#endif
    return scores;
}
