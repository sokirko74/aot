#include "JVisualSynAnParamBuilder.h"
#include "AotRuDaemon.h"

#include "common/BigramsReader.h"
#include "seman/SemanLib/VisualGraph.h"

TAotRuHttpServer::TAotRuHttpServer()
    : TRMLHttpServer(), RussianSyntaxHolder(morphRussian), GermanSyntaxHolder(morphGerman)
{
}

std::string TAotRuHttpServer::ProcessBigrams(TDaemonParsedRequest& request)
{
    int minBigramsFreq = std::stoi(request.GetParam("minBigramsFreq"));
    bool directBigrams = request.HasParam("direct");
    std::string sortMode = request.GetParam("sortMode");
    std::string wordForm = request.Query;
    return GetConnectedWords(wordForm, minBigramsFreq, directBigrams, sortMode, request.Langua);
}

std::string TAotRuHttpServer::ProcessMorphology(TDaemonParsedRequest& request)
{
    bool withParadigms = request.HasParam("withparadigms");
    const CMorphanHolder& h = GetMHolder(request.Langua);
    std::string wordForm = request.Query;
    return h.LemmatizeJson(wordForm, withParadigms);
};

std::string TAotRuHttpServer::ProcessSyntax(TDaemonParsedRequest& request)
{
    if (request.Langua == morphEnglish)
    {
        throw CExpc("unsupported language");
    }
    CSyntaxHolder* P = (request.Langua == morphRussian) ? &RussianSyntaxHolder : &GermanSyntaxHolder;
    return BuildJson(P, request.Query);
};

std::string TAotRuHttpServer::Translate(const std::string& russian, const std::string& topic)
{
    std::string eng = SemBuilder.TranslateRussianText(russian, topic);
    return Format("{\"translation\": \"%s\"}", eng.c_str());
}

std::string TAotRuHttpServer::BuildRusGraph(const std::string& russian, const std::string& topic)
{
    try
    {
        LOGI << "Build Graph: " << russian;
        CSemOptions opts;
        opts.m_Domain = topic;
        opts.m_PanicTreeVariantCount = 20000;
        SemBuilder.FindSituations(russian, opts);
        CVisualSemGraph graph;
        graph.InitFromSemantics(SemBuilder);
        graph.SetGraphLayout();
        return graph.GetResultStr();
    }
    catch (CExpc&)
    {
        throw;
    }
    catch (...)
    {
        throw CExpc("Error in Seman\n");
    }
};

std::string TAotRuHttpServer::ProcessSemantics(TDaemonParsedRequest& req)
{
    std::string topic = req.GetParam("topic");
    // at most 150 bytes, cut at a boundary of a utf-8 character (a cut inside a character crashed the semantics)
    if (req.Query.length() > 150)
    {
        size_t end = 150;
        while (end > 0 && (static_cast<unsigned char>(req.Query[end]) & 0xC0) == 0x80)
        {
            end--;
        }
        req.Query = req.Query.substr(0, end) + " ...";
    }
    if (req.Action == "graph")
    {
        return BuildRusGraph(req.Query, topic);
    }
    return Translate(req.Query, topic);
}

void TAotRuHttpServer::Load(bool loadBigrams)
{
    LOGI << "Loading Russian Syntax";
    RussianSyntaxHolder.LoadSyntax();

    LOGI << "Loading German Syntax";
    GermanSyntaxHolder.LoadSyntax();

    LOGI << "Loading English Morphology";
    EnglishMorphHolder.LoadMorphology(morphEnglish);

    if (loadBigrams)
    {
        auto path = fs::path(GetRmlVariable()) / "Dicts" / "Bigrams";
        if (!fs::exists(path))
            throw CExpc(Format("cannot find bigrams directory: %s", path.string().c_str()));
        InitializeBigrams(path.string());
    }

    CSemanticsHolder* pData = SemBuilder.m_RusStr.m_pData;
    try
    {
        LOGI << "Init Preseman (the Russian syntax is shared with the syntax requests)";
        pData->SetRussianSyntaxHolder(&RussianSyntaxHolder);
        pData->Init();

        LOGI << "Init Seman";
        pData->Initialize();

        LOGI << "InitializeIndices";
        pData->InitializeIndices();
    }
    catch (...)
    {
        LOGE << Format("Error in loading the semantics: %s\n", pData->m_LastError.c_str());
        throw;
    }
};

std::string TAotRuHttpServer::OnParsedRequest(TDaemonParsedRequest& req)
{
    if (req.Action == "morph")
    {
        return ProcessMorphology(req);
    }
    else if (req.Action == "bigrams")
    {
        return ProcessBigrams(req);
    }
    else if (req.Action == "syntax")
    {
        return ProcessSyntax(req);
    }
    else if (req.Action == "graph" || req.Action == "translate")
    {
        return ProcessSemantics(req);
    }
    else
    {
        throw CExpc("unknown action");
    }
}
