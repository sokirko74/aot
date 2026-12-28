"""harvest2.py RULES FLIB_DIR OUT_TSV WORKER NW: the n-gram edge rules (rules_20_095.json: an edge j <- h with a UD
relation in an n-gram of AOT tags, precision >= 0.95 on SynTagRus train) applied to the tagged Flibusta sentences;
the preposition (a "case" child) is folded into its noun: "ходить в баню" -> obl ХОДИТЬ в БАНЯ. Writes
"rel TAB head TAB prep TAB dep TAB count"; a dependent with two predicted heads and an ambiguous lemma are skipped."""
import sys, os, glob, json, collections, gzip
NMAX = 5
RULES, FLIB, OUT, WORKER, NW = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
rules = {tuple(k.split('\x01')): v for k, v in json.load(open(RULES, encoding='utf8')).items()}
SKIP = {'punct', 'case', 'cc', 'fixed', 'flat', 'mark'}


def sentences(path):
    sent = []
    for line in (gzip.open(path, 'rt', encoding='utf8') if path.endswith('.gz') else open(path, encoding='utf8')):
        line = line.rstrip('\n')
        if not line:
            if sent:
                yield sent
            sent = []
            continue
        sent.append(line.split('\t'))
    if sent:
        yield sent


cnt = collections.Counter()
for f in sorted(glob.glob(os.path.join(FLIB, '*.tsv')) + glob.glob(os.path.join(FLIB, '*.tsv.gz')))[WORKER::NW]:
    for sent in sentences(f):
        tags = ['<S>'] + [t[2] if len(t) > 2 else '?' for t in sent]
        pred = collections.defaultdict(set)
        L = len(tags)
        for s in range(L - 1):
            for n in range(2, min(NMAX, L - s) + 1):
                r = rules.get(tuple(tags[s:s + n]))
                if r:
                    for j, h, rel in r:
                        pred[j + s].add((h + s, rel))
        prep = {}
        for d, hs in pred.items():
            if len(hs) == 1:
                h, rel = next(iter(hs))
                if rel == 'case':
                    prep[h] = sent[d - 1][1].lower()
        for d, hs in pred.items():
            if len(hs) != 1:
                continue
            h, rel = next(iter(hs))
            if rel in SKIP or h == 0:
                continue
            hl, dl = sent[h - 1][1], sent[d - 1][1]
            if '|' in hl or '|' in dl:
                continue
            cnt[(rel, hl, prep.get(d, ''), dl)] += 1
with open(OUT, 'w', encoding='utf8') as f:
    for k, c in cnt.items():
        f.write('\t'.join(k) + '\t%d\n' % c)
