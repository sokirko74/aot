"""dev = the first 200 sentences of the SynTagRus test (we look at its errors), heldout = the next 1000 (only for
the measurements, do not look at its sentences)."""
import os
SRC = os.path.expanduser("~/data/UD_Russian-SynTagRus/ru_syntagrus-ud-test.conllu")
SETS = {"dev": (0, 200), "heldout": (200, 1200)}
blocks = open(SRC, encoding="utf-8").read().strip().split("\n\n")
DATA = os.environ.get("SYNTAGRUS_EVAL_DATA", os.path.expanduser("~/data/syntag_rus/eval"))
os.makedirs(DATA, exist_ok=True)
for name, (a, b) in SETS.items():
    part = blocks[a:b]
    open(os.path.join(DATA, name + ".conllu"), "w", encoding="utf-8").write("\n\n".join(part) + "\n\n")
    texts = [next(l[len("# text = "):] for l in blk.split("\n") if l.startswith("# text = ")) for blk in part]
    open(os.path.join(DATA, name + ".txt"), "w", encoding="utf-8").write("\n".join(texts) + "\n")
    print(name, len(part), "sentences,", sum(len(t.split()) for t in texts), "words")
