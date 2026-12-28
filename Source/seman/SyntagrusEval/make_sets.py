"""dev1 = the first 200 sentences of the SynTagRus test (its errors were looked at until 2026-12-26, now a regression
set), heldout = the next 1000 (only for the measurements, do not look at its sentences), dev2 = the next 200 (we look
at its errors since 2026-12-26), heldout2 = the last 1000 sentences of the test (since 2026-12-28, instead of heldout,
which was measured too often; only for the measurements)."""
import os
SRC = os.path.expanduser("~/data/UD_Russian-SynTagRus/ru_syntagrus-ud-test.conllu")
SETS = {"dev1": (0, 200), "heldout": (200, 1200), "dev2": (1200, 1400), "heldout2": (7800, 8800)}
blocks = open(SRC, encoding="utf-8").read().strip().split("\n\n")
DATA = os.environ.get("SYNTAGRUS_EVAL_DATA", os.path.expanduser("~/data/syntag_rus/eval"))
os.makedirs(DATA, exist_ok=True)
for name, (a, b) in SETS.items():
    part = blocks[a:b]
    open(os.path.join(DATA, name + ".conllu"), "w", encoding="utf-8").write("\n\n".join(part) + "\n\n")
    texts = [next(l[len("# text = "):] for l in blk.split("\n") if l.startswith("# text = ")) for blk in part]
    open(os.path.join(DATA, name + ".txt"), "w", encoding="utf-8").write("\n".join(texts) + "\n")
    print(name, len(part), "sentences,", sum(len(t.split()) for t in texts), "words")
