# The neural tagger of MAPost (model v6, int8)

The disambiguation model of `Source/synan/MAPostLib/NeuralTagger.cpp` (rubert-tiny2 fine-tuned on the corpus
nkrya2005 and the parts train and dev of UD SynTagRus converted to the readings of aot (`~/data/syntag_rus/aot_xml`,
`nn/run_v6.sh`, 2026-12-24; the test part of SynTagRus is the dev / heldout of the seman of RML and is not taken); the
encoder quantized to int8 by `nn/export_onnx.py OUT --int8`). RML always links ONNX
Runtime (`apt install libonnxruntime-dev`, the executables are dynamic). Every program that loads the Russian syntax
takes the model from `RML_NEURAL_TAGGER_RU` of `Bin/rml.ini`; an environment variable `RML_NEURAL_TAGGER_RU` overrides it
(empty: no model; the tests Mapost_Russian set it empty).

The test split of the corpus (209905 words, 123578 ambiguous): int8 96.42% / 93.93%, float32 96.44% / 93.96%;
at the threshold 0.95 18.8% of the ambiguous words unresolved, 0.78% errors. SynTagRus dev of seman F1 0.879 (v5 0.878).
(v5: int8 96.13% / 93.43%, 20.1% unresolved, 0.84% errors; v4: 96.10% / 93.37%.) The labels of the corpus were the
ones before the agreement of the conventions with SynTagRus (уж, ли, даже, как, просто: 2026-12-24).

MAPost does not let the model choose the gender of КОТОРЫЙ (the syntax checks the agreement with the antecedent).
The model disambiguates the words of the oborots too; if it is not sure (< 0.95), it still deletes a homonym 1000 times
less probable than the best one ("то ли": the measure ЛИ С).
