# The neural tagger of MAPost (model v4, int8)

The disambiguation model of `Source/synan/MAPostLib/NeuralTagger.cpp` (rubert-tiny2 fine-tuned on the corpus
nkrya2005, `nn/run_v4.sh`; the encoder quantized to int8 by `nn/export_onnx.py OUT --int8`). RML always links ONNX
Runtime (`apt install libonnxruntime-dev`, the executables are dynamic). Every program that loads the Russian syntax
takes the model from `RML_NEURAL_TAGGER_RU` of `Bin/rml.ini`; an environment variable `RML_NEURAL_TAGGER_RU` overrides it
(empty: no model). TestMapost takes it only from `--neural-tagger`.

The test split of the corpus (209899 words, 123538 ambiguous): int8 96.10% / 93.37%, float32 96.08% / 93.34%;
at the threshold 0.95 20.6% of the ambiguous words unresolved, 0.80% errors (float32 0.79%).
