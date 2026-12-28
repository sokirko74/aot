"""ngram_aot.py [MINC] [MINP]: the n-gram edge rules (see ngram_edges.py) with the morphology of AOT (TestMapost, the
homonyms that mapost leaves are kept in the tag: "С_вн|им|рд") instead of the gold morphology of SynTagRus. The tags
are put on the gold tokens (evallib.align), the rules are learned on train and measured on dev1, dev2, heldout."""
import glob, os, sys, subprocess, collections, tempfile
sys.path.insert(0, os.path.expanduser('~/proj/RML/Source/seman/SyntagrusEval'))
from evallib import align, align_spans

MINC = int(sys.argv[1]) if len(sys.argv) > 1 else 10
MINP = float(sys.argv[2]) if len(sys.argv) > 2 else 0.9
NMAX = 5
RML = os.path.expanduser('~/proj/RML')
MAPOST = RML + '/build/Source/synan/TestMapost/TestMapost'
WORK = os.path.dirname(os.path.abspath(__file__))
FUNC_POS = {'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД'}
POSES = {'С', 'П', 'Г', 'МС', 'МС-П', 'МС-ПРЕДК', 'Н', 'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД', 'ЧИСЛ', 'ЧИСЛ-П', 'ИНФИНИТИВ',
         'ПРИЧАСТИЕ', 'ДЕЕПРИЧАСТИЕ', 'КР_ПРИЛ', 'КР_ПРИЧАСТИЕ', 'ПРЕДК', 'ВВОДН', 'ФРАЗ'}
CASES = ['им', 'рд', 'дт', 'вн', 'тв', 'пр', 'зв']


def read_conllu(path):
    sent, text = [], None
    for line in open(path, encoding='utf8'):
        if line.startswith('# text = '):
            text = line[9:].rstrip('\n')
        if line.startswith('#'):
            continue
        if not line.strip():
            if sent:
                yield text, sent
            sent = []
            continue
        c = line.rstrip('\n').split('\t')
        if '-' in c[0] or '.' in c[0]:
            continue
        sent.append(c)
    if sent:
        yield text, sent


def reading_tag(rest):
    # rest: the items after "+"/"-": LEMMA [*] [type grammems,] POS grammems, POS grammems, ...
    lemma, items = rest[0], rest[1:]
    tags, pos = set(), None
    cases = collections.defaultdict(set)
    for it in items:
        if it == '*':
            continue
        if it in POSES:
            pos = it
            cases[pos]
            continue
        if pos:
            for g in it.strip(',').split(','):
                if g in CASES:
                    cases[pos].add(g)
    for p, cs in cases.items():
        if p in FUNC_POS:
            tags.add(lemma.lower())
        else:
            tags.add(p + ('_' + ''.join(c for c in CASES if c in cs) if cs else ''))
    return tags


def mapost(lines):
    # the tokens of each line: [(word, tag)]
    with tempfile.TemporaryDirectory(dir=WORK) as d:
        inp, out = os.path.join(d, 'in.txt'), os.path.join(d, 'out.txt')
        open(inp, 'w', encoding='utf8').write('\n'.join(lines) + '\n')
        subprocess.run([MAPOST, '--language', 'Russian', '--input-file', inp, '--output-file', out], check=True,
                       env=dict(os.environ, RML=RML), capture_output=True)
        starts, pos = [], 0
        for l in lines:
            starts.append(pos)
            pos += len(l) + 1
        res = [[] for _ in lines]
        cur = None
        import bisect
        for line in open(out, encoding='utf8'):
            if not line.strip():
                continue
            parts = line.split()
            indented = line[0] in ' \t'
            word, off = parts[0], int(parts[1])
            if 'PUN' in parts[3:6] and '+' not in parts and '-' not in parts:
                tags = {word}
            else:
                sign = next((i for i, x in enumerate(parts) if x in ('+', '-') and i >= 3), None)
                tags = reading_tag(parts[sign + 1:]) if sign is not None else {'?'}
            if indented and cur is not None and cur[0] == word and cur[1] == off:
                cur[2].update(tags)
                continue
            k = bisect.bisect_right(starts, off) - 1
            cur = [word, off, set(tags)]
            res[k].append(cur)
        return [[(w, '|'.join(sorted(t))) for w, _, t in toks] for toks in res]


def tagged(conllu_files):
    sents = [s for f in conllu_files for s in read_conllu(f)]
    toks = mapost([t for t, _ in sents])
    out = []
    for (text, gold), aot in zip(sents, toks):
        gw = [c[1] for c in gold]
        aw = [w for w, _ in aot]
        m = align(aw, gw)
        spans = align_spans(aw, gw, m)
        tags = ['?'] * len(gold)
        for i, j in m.items():
            tags[j] = aot[i][1]
        for i, js in spans.items():
            for j in js[1:]:
                tags[j] = aot[i][1]
        out.append((gold, tags))
    return out


def ngrams(gold, tags):
    tags = ['<S>'] + tags
    heads = [-1] + [int(c[6]) for c in gold]
    for n in range(2, NMAX + 1):
        for s in range(0, len(tags) - n + 1):
            key = tuple(tags[s:s + n])
            if '?' in key:
                continue
            edges = frozenset((j - s, heads[j] - s) for j in range(max(s, 1), s + n) if s <= heads[j] < s + n and heads[j] > 0)
            yield key, s, edges


def main():
    train = tagged(sorted(glob.glob(os.path.expanduser('~/data/UD_Russian-SynTagRus/*train*.conllu'))))
    unk = sum(t.count('?') for _, t in train); ntok = sum(len(t) for _, t in train)
    print(f'train tokens {ntok}, without an AOT tag {unk} ({unk/ntok:.1%})')
    occ = collections.Counter(); ecnt = collections.Counter()
    for gold, tags in train:
        for key, s, edges in ngrams(gold, tags):
            occ[key] += 1
            for e in edges:
                ecnt[(key, e)] += 1
    rules = collections.defaultdict(set)
    for (key, e), c in ecnt.items():
        if occ[key] >= MINC and c / occ[key] >= MINP:
            rules[key].add(e)
    print('rules', sum(len(v) for v in rules.values()))

    D = os.path.expanduser('~/data/syntag_rus/eval/')
    test = tagged([D + f for f in ('dev1.conllu', 'dev2.conllu', 'heldout.conllu')])
    FUNC_UD = {'ADP', 'CCONJ', 'SCONJ', 'PART'}
    tot = collections.Counter(); cov = collections.Counter(); good = collections.Counter()
    for gold, tags in test:
        pred = {}
        for key, s, edges in ngrams(gold, tags):
            for (j, h) in rules.get(key, ()):
                pred[j + s] = h + s
        for k, c in enumerate(gold, 1):
            if c[3] == 'PUNCT':
                continue
            for grp in ('all', 'function' if c[3] in FUNC_UD else 'content'):
                tot[grp] += 1
                if k in pred:
                    cov[grp] += 1
                    good[grp] += pred[k] == int(c[6])
    for grp in ('all', 'function', 'content'):
        print(f'{grp:9s}: {tot[grp]} edges, covered {cov[grp]/tot[grp]:.1%}, precision {good[grp]/max(1,cov[grp]):.1%}')


if __name__ == '__main__':
    main()
