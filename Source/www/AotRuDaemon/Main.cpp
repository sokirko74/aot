#include "AotRuDaemon.h"

#include "nlp_base/common/utilit.h"
#include "nlp_base/common/argparse.h"

void initArgParser(int argc, const char** argv, ArgumentParser& parser)
{
    parser.AddArgument("--host", "0.0.0.0 or other ip");
    parser.AddArgument("--port", "17017");
    parser.AddArgument("--log-level", "log level", true);
    parser.AddOption("--skipbigrams");
    parser.Parse(argc, argv);
}

int main(int argc, const char** argv)
{
    ArgumentParser args;
    initArgParser(argc, argv, args);
    auto log_path = GetLogPath("aot_ru_daemon.log");
    init_plog(args.GetLogLevel(), log_path, false);
    bool skipBigrams = args.Exists("skipbigrams");

    TAotRuHttpServer Server;
    try
    {
        GlobalLoadMorphHolder(morphRussian);
        GlobalLoadMorphHolder(morphGerman);
        GlobalLoadMorphHolder(morphEnglish);
        DealWithLockFile("aot_ru_daemon.lck");
        Server.Initialize(args.Retrieve("host"), atoi(args.Retrieve("port").c_str()));
        Server.Load(!skipBigrams);
        Server.Start();
    }
    catch (std::exception& c)
    {
        LOGE << c.what() << "\n";
        return 1;
    }
    catch (...)
    {
        LOGE << "General exception";
        return 1;
    };
    return 0;
}
