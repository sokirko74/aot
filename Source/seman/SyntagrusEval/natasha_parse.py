import sys, json
from natasha import Segmenter, NewsEmbedding, NewsMorphTagger, NewsSyntaxParser, Doc
seg = Segmenter(); emb = NewsEmbedding(); morph = NewsMorphTagger(emb); syn = NewsSyntaxParser(emb)
out = []
for line in open(sys.argv[1], encoding="utf-8"):
    doc = Doc(line.strip()); doc.segment(seg); doc.tag_morph(morph); doc.parse_syntax(syn)
    toks, heads = [], []
    ids = {}
    for s in doc.sents:
        for t in s.tokens: ids[t.id] = len(ids)
    for s in doc.sents:
        for t in s.tokens:
            toks.append(t.text); heads.append(ids.get(t.head_id, -1))
    out.append({"tokens": toks, "heads": heads})
json.dump(out, open(sys.argv[2], "w"), ensure_ascii=False)
