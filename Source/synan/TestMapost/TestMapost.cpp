//================================
// ==========   Dialing Lemmatizer (www.aot.ru)
//================================

#include "nlp_base/common/utilit.h"
#include "nlp_base/common/argparse.h"
#include "../SynanLib/SyntaxHolder.h"

#include <iostream>
#include <fstream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <locale.h>

void initArgParser(int argc, const char** argv, ArgumentParser& parser)
{
    parser.AddOption("--help");
    parser.AddArgument("--language", "language");
    parser.AddArgument("--input-file", "specify file for input text in utf-8", true);
    parser.AddArgument("--output-file", "specify file for tokens table", true);
    parser.AddArgument("--input-file-mask", "c:/*.txt", true);
    parser.AddOption("--print-ancodes");
    parser.AddArgument("--log-level", "log level", true);
    parser.AddArgument("--neural-tagger", "the directory of the neural tagger (nn/export_onnx.py)", true);
    parser.AddArgument("--neural-threshold", "the probability of the neural tagger to disambiguate (0.95)", true);
    parser.AddArgument("--neural-threads", "the threads of the neural tagger (1)", true);

    parser.Parse(argc, argv);
}

int main(int argc, const char** argv)
{
    ArgumentParser args;
    initArgParser(argc, argv, args);
    MorphLanguageEnum language = args.GetLanguage();
    init_plog(args.GetLogLevel(), "mapost_test.log");
    GlobalLoadMorphHolder(language);
    CSyntaxHolder H(language);
    try
    {
        // the neural tagger only from --neural-tagger, not from RML_NEURAL_TAGGER_RU of rml.ini (the references of the
        // tests without the model)
        SetNeuralTaggerFromSettings(false);
        H.LoadSyntax();

        H.m_pPostMorph->m_bHumanFriendlyOutput = !args.Exists("print-ancodes");
        if (args.Exists("neural-tagger"))
        {
            double threshold = args.Exists("neural-threshold") ? std::stod(args.Retrieve("neural-threshold")) : 0.95;
            int threads = args.Exists("neural-threads") ? std::stoi(args.Retrieve("neural-threads")) : 1;
            H.m_pPostMorph->LoadNeuralTagger(args.Retrieve("neural-tagger"), threshold, threads);
        }
        std::vector<std::pair<std::string, std::string>> file_pairs;

        if (args.Exists("input-file-mask"))
        {
            auto file_names = list_path_by_file_mask(args.Retrieve("input-file-mask"));
            for (auto filename : file_names)
            {
                file_pairs.push_back({filename, filename + ".mapost"});
            }
        }
        else
        {
            file_pairs.push_back({args.Retrieve("input-file"), args.Retrieve("output-file")});
        }

        for (auto& p : file_pairs)
        {
            LOGI << "process file " << p.first;
            int dummy;
            if (!H.BuildLemText(p.first, true, dummy))
            {
                return 1;
            }

#ifdef _DEBUG
            H.m_LemText.SaveToFile("before.lem");
#endif

            H.m_pPostMorph->ProcessData(H.m_LemText);
            H.m_LemText.SaveToFile(p.second);
        }
    }
    catch (CExpc e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
    catch (std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
    return 0;
}
