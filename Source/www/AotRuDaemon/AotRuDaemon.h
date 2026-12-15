#pragma once

#include "common/http_server.h"
#include "synan/SynanLib/SyntaxHolder.h"
#include "seman/SemanLib/SemStructureBuilder.h"
#include "nlp_base/lemmatizer_base_lib/MorphanHolder.h"

// The http daemon of aot.ru: morphology, bigrams, syntax (the former SynanDaemon) and semantics, translation (the
// former SemanDaemon) in one process. The semantics uses the Russian syntax of the syntax requests (one MAPost with
// the neural tagger and one set of the Russian dictionaries in memory); the requests are serialized by TRMLHttpServer.
class TAotRuHttpServer : public TRMLHttpServer {
    CSyntaxHolder RussianSyntaxHolder;
    CSyntaxHolder GermanSyntaxHolder;
    CMorphanHolder EnglishMorphHolder;
    CSemStructureBuilder SemBuilder;

    std::string ProcessMorphology(TDaemonParsedRequest& request);
    std::string ProcessBigrams(TDaemonParsedRequest& request);
    std::string ProcessSyntax(TDaemonParsedRequest& request);
    std::string Translate(const std::string& russian, const std::string& topic);
    std::string BuildRusGraph(const std::string& russian, const std::string& topic);
    std::string ProcessSemantics(TDaemonParsedRequest& request);

public:
    TAotRuHttpServer();
    virtual ~TAotRuHttpServer() {};
    std::string OnParsedRequest(TDaemonParsedRequest&) override;
    void Load(bool loadBigrams);
};
