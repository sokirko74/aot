"""harvest.py RULES_OR_LEARN FLIB_DIR OUT_TSV [MINC MINP]: the n-gram rules of ngram_aot.py (an edge "j <- h"
inside an n-gram of AOT tags that holds in >= MINP of >= MINC occurrences in SynTagRus train) applied to the tagged
Flibusta sentences (flib_tag.py); counts the pairs (head lemma, dependent lemma); a dependent with two
different predicted heads is skipped. RULES_OR_LEARN: a rules json, or "learn:PATH" to learn the rules and save them."""
import sys, os, glob, json, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

NMAX = 5
arg, FLIB, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
MINC = int(sys.argv[4]) if len(sys.argv) > 4 else 20
MINP = float(sys.argv[5]) if len(sys.argv) > 5 else 0.95


def learn(path):
    sys.argv = [sys.argv[0]]
    import ngram_aot as na  # runs the unlabeled evaluation of ngram_aot.py first, its tagger is reused
    train = na.tagged(sorted(glob.glob(os.path.expanduser('~/data/UD_Russian-SynTagRus/*train*.conllu'))))
    occ, ecnt = collections.Counter(), collections.Counter()
    for gold, tags in train:
        t = ['<S>'] + tags
        heads = [-1] + [int(c[6]) for c in gold]
        rels = [''] + [c[7].split(':')[0] for c in gold]
        for n in range(2, NMAX + 1):
            for s in range(0, len(t) - n + 1):
                key = tuple(t[s:s + n])
                if '?' in key:
                    continue
                occ[key] += 1
                for j in range(max(s, 1), s + n):
                    if s <= heads[j] < s + n and heads[j] > 0:
                        ecnt[(key, j - s, heads[j] - s)] += 1
    rules = collections.defaultdict(list)
    for (key, j, h), c in ecnt.items():
        if occ[key] >= MINC and c / occ[key] >= MINP:
            rules['\x01'.join(key)].append((j, h))
    json.dump(rules, open(path, 'w', encoding='utf8'), ensure_ascii=False)
    return rules


if arg.startswith('learn:'):
    rules = learn(arg[6:])
else:
    rules = json.load(open(arg, encoding='utf8'))
rules = {tuple(k.split('\x01')): v for k, v in rules.items()}
print('rules', sum(len(v) for v in rules.values()), file=sys.stderr)


def sentences(path):
    sent = []
    for line in open(path, encoding='utf8'):
        line = line.rstrip('\n')
        if not line:
            if sent:
                yield sent
            sent = []
            continue
        sent.append(line.split('\t'))
    if sent:
        yield sent


triples = collections.Counter()
nsent = nedges = 0
for f in sorted(glob.glob(os.path.join(FLIB, '*.tsv'))):
    for sent in sentences(f):
        nsent += 1
        tags = ['<S>'] + [t[2] for t in sent]
        pred = collections.defaultdict(set)
        for n in range(2, NMAX + 1):
            for s in range(0, len(tags) - n + 1):
                for j, h in rules.get(tuple(tags[s:s + n]), ()):
                    pred[j + s].add(h + s)
        for d, hs in pred.items():
            if len(hs) != 1:
                continue
            h = next(iter(hs))
            hl, dl = sent[h - 1][1], sent[d - 1][1]
            if '|' in hl or '|' in dl:  # an ambiguous lemma
                continue
            triples[(hl, dl)] += 1
            nedges += 1
with open(OUT, 'w', encoding='utf8') as f:
    for (h, d), c in triples.most_common():
        f.write('%s\t%s\t%d\n' % (h, d, c))
print('sentences', nsent, 'edges', nedges, 'triples', len(triples), file=sys.stderr)
