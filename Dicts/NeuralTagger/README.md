# The neural tagger of MAPost (model v7, int8)

The disambiguation model of `Source/synan/MAPostLib/NeuralTagger.cpp` (rubert-tiny2 fine-tuned on the corpus
nkrya2005 and the parts train and dev of UD SynTagRus converted to the readings of aot (`~/data/syntag_rus/aot_xml`,
`nn/run_v7.sh`, 2026-12-25, after the agreement of the conventions of the two corpora; the test part of SynTagRus is the dev / heldout of the seman of RML and is not taken); the
encoder quantized to int8 by `nn/export_onnx.py OUT --int8`). RML always links ONNX
Runtime (`apt install libonnxruntime-dev`, the executables are dynamic). Every program that loads the Russian syntax
takes the model from `RML_NEURAL_TAGGER_RU` of `Bin/rml.ini`; an environment variable `RML_NEURAL_TAGGER_RU` overrides it
(empty: no model; the tests Mapost_Russian set it empty).

The test split of the corpus (209908 words, 122386 ambiguous, the agreed labels): int8 96.62% / 94.21% (v6 on the same
labels 96.42% / 93.86%); at the threshold 0.95 17.4% of the ambiguous words unresolved (v6 18.5%), 0.82% errors (v6
0.85%). SynTagRus dev of seman F1 0.879 (v6 0.879). The agreement (nkrya2005 README, 2026-12-24/25): уж, ли, даже, же
ЧАСТ only; как, просто, да, только, чего, то, равно, давай, там, это, когда, его/их by the conventions of aot in both
corpora; the frequent words of SynTagRus without a reading. Won against v6: "Его отца" ПРИЛ_СУЩ, "печь хлеб, который
посеял", "Давай работать" ДАВАЙ ЧАСТ; lost (corpora100): "лица, не
заинтересованные" (an adjective), "обязательно для руководителя" (Н), "то у этого начальства" (ТОТ МС-П).
(v6: int8 96.42% / 93.93% on the old labels; v5 96.13% / 93.43%; v4 96.10% / 93.37%.)

ЧТО is not touched by the model (HomonymFixList.txt: KEEP for all its homonyms, MAPostNeural.cpp), seman chooses
between СОЮЗ and МС ("Ощущение, что за нами следят", "он знал, что будет скучать по ней": that).

MAPost does not let the model choose the gender of КОТОРЫЙ (the syntax checks the agreement with the antecedent).
The model disambiguates the words of the oborots too; if it is not sure (< 0.95), it still deletes a homonym 1000 times
less probable than the best one ("то ли": the measure ЛИ С).
