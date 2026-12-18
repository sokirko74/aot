// The test of CWordPieceTokenizer (the tokenizer of the neural tagger of MAPost) against HuggingFace:
// input: a sentence per line, the words separated by tabs; output: the ids, "|", the first subtoken of every word.
// test/wordpiece/input.txt.expected was made by the tokenizer of rubert-tiny2 with test/wordpiece/vocab.txt

#include "../MAPostLib/WordPieceTokenizer.h"

#include <fstream>
#include <iostream>
#include <sstream>

int main(int argc, const char** argv)
{
    if (argc != 4)
    {
        std::cerr << "TestWordPiece vocab.txt input.txt output.txt\n";
        return 1;
    }
    CWordPieceTokenizer t;
    t.Load(argv[1]);
    std::ifstream inp(argv[2]);
    std::ofstream out(argv[3]);
    std::string line;
    while (std::getline(inp, line))
    {
        std::vector<std::string> words;
        std::stringstream ss(line);
        std::string w;
        while (std::getline(ss, w, '\t'))
            words.push_back(w);
        if (!line.empty() && line.back() == '\t')
            words.push_back("");
        std::vector<int> first;
        auto ids = t.Encode(words, 256, first);
        for (size_t i = 0; i < ids.size(); i++)
            out << (i ? " " : "") << ids[i];
        out << " |";
        for (int f : first)
            out << " " << f;
        out << "\n";
    }
    return 0;
}
