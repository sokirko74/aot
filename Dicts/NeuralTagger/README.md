# The neural tagger of MAPost (model v5, int8)

The disambiguation model of `Source/synan/MAPostLib/NeuralTagger.cpp` (rubert-tiny2 fine-tuned on the corpus
nkrya2005, `nn/run_v5.sh`: as v4, but the words set off by punctuation that can be parenthetical are ВВОДН; the encoder
quantized to int8 by `nn/export_onnx.py OUT --int8`). RML always links ONNX
Runtime (`apt install libonnxruntime-dev`, the executables are dynamic). Every program that loads the Russian syntax
takes the model from `RML_NEURAL_TAGGER_RU` of `Bin/rml.ini`; an environment variable `RML_NEURAL_TAGGER_RU` overrides it
(empty: no model). TestMapost takes it only from `--neural-tagger`.

The test split of the corpus (209905 words, 123541 ambiguous): int8 96.13% / 93.43%, float32 96.15% / 93.46%;
at the threshold 0.95 20.1% of the ambiguous words unresolved, 0.84% errors (float32 0.81%).
(v4: int8 96.10% / 93.37%, 20.6% unresolved, 0.80% errors.)

MAPost does not let the model choose the gender of КОТОРЫЙ (the syntax checks the agreement with the antecedent).
The model disambiguates the words of the oborots too; if it is not sure (< 0.95), it still deletes a homonym 1000 times
less probable than the best one ("то ли": the measure ЛИ С).
