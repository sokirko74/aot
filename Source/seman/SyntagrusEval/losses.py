"""losses.py [MAXLEN] [SET]: the sentences of SET (dev2 by default, dev3) where Natasha has a gold relation and seman has not (never run it on heldout)"""
import sys, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from evallib import read_gold, seman_pairs, natasha_pairs, gold_edges
DATA = os.environ.get("SYNTAGRUS_EVAL_DATA", os.path.expanduser("~/data/syntag_rus/eval"))
maxlen = int(sys.argv[1]) if len(sys.argv) > 1 else 18
SET = sys.argv[2] if len(sys.argv) > 2 else "dev2"
assert SET in ("dev2", "dev3"), "never run it on dev1 or heldout"
golds = read_gold(os.path.join(DATA, SET + ".conllu"))
sem = json.load(open(os.path.join(DATA, SET + ".seman.json")))
nat = json.load(open(os.path.join(DATA, SET + ".natasha.json")))
sp, _ = seman_pairs(sem, golds)
npairs = natasha_pairs(nat, golds)
for k, ((rels, merged), (nrels, _), g, s) in enumerate(zip(sp, npairs, golds, sem)):
    nat_e = {frozenset((next(iter(a)), next(iter(b)))) for a, b in nrels}
    words = [t[0] for t in g]
    bad = [f"{words[d]}->{words[h]}" for h, d in gold_edges(g)
           if not (any((h in a and d in b) or (d in a and h in b) for a, b in rels) or any(h in t and d in t for t in merged))
           and frozenset((h, d)) in nat_e]
    if bad and len(g) <= maxlen:
        print(k, len(g), bad, "|", s["input"])
