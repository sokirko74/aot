"""wiki_tag.py WORKER NWORKERS OUTDIR [TESTMAPOST]: the Russian Wikipedia (~/data/ruwiki/ruwiki_text.txt, "title TAB
text" per article) through TestMapost, every NWORKERS-th batch of BATCH articles starting from WORKER; the output is
the format of flib_tag.py, gzipped (OUTDIR/wWORKER_BATCH.tsv.gz: "word TAB lemma TAB tag" per token, an empty line between
sentences). The stress marks are removed ("Литва́"). A batch that is done is not redone (restart-safe)."""
import glob
import itertools
import os, re, subprocess, sys, collections, bisect, gzip

WORKER, NW, OUT = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
MAPOST = sys.argv[4] if len(sys.argv) > 4 else os.path.expanduser('~/proj/RML/build/Source/synan/TestMapost/TestMapost')
RML = os.path.expanduser('~/proj/RML')
TEXT = os.environ.get('WIKI_TEXT', os.path.expanduser('~/data/ruwiki/ruwiki_text.txt'))
BATCH = 500
MAXWORDS = 120
FUNC_POS = {'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД'}
POSES = {'С', 'П', 'Г', 'МС', 'МС-П', 'МС-ПРЕДК', 'Н', 'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД', 'ЧИСЛ', 'ЧИСЛ-П', 'ИНФИНИТИВ',
         'ПРИЧАСТИЕ', 'ДЕЕПРИЧАСТИЕ', 'КР_ПРИЛ', 'КР_ПРИЧАСТИЕ', 'ПРЕДК', 'ВВОДН', 'ФРАЗ'}
CASES = ['им', 'рд', 'дт', 'вн', 'тв', 'пр', 'зв']
SENT_RE = re.compile(r'(?<=[.!?…])\s+(?=[«"„(—–-]?\s*[А-ЯЁA-Z0-9])')
STRESS = re.compile('[̀́]')
# the references of an article: "Дата обращения: ...", "Архивная копия от ...", "Архивировано из оригинала ..."
REFS = re.compile(r'Дата обращения|Архивная копия|Архивировано|ISBN|ISSN|doi:|Проверено \d|\bС\. \d|\bP\. \d|\bpp?\. \d')


def sentences(text):
    res = []
    for s in SENT_RE.split(' '.join(STRESS.sub('', text).split())):
        if 2 <= len(s.split()) <= MAXWORDS and re.search('[а-яё]', s) and not REFS.search(s):
            res.append(s)
    return res


def reading(rest):
    lemma, items = rest[0], rest[1:]
    pos, cases = None, collections.defaultdict(set)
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
    tags = set()
    for p, cs in cases.items():
        tags.add(lemma.lower() if p in FUNC_POS else p + ('_' + ''.join(c for c in CASES if c in cs) if cs else ''))
    return lemma, tags


def mapost(lines, base):
    inp, out = base + '.in', base + '.out'
    open(inp, 'w', encoding='utf8').write('\n'.join(lines) + '\n')
    subprocess.run([MAPOST, '--language', 'Russian', '--input-file', inp, '--output-file', out], check=True,
                   env=dict(os.environ, RML=RML), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    starts, p = [], 0
    for l in lines:
        starts.append(p)
        p += len(l) + 1
    res = [[] for _ in lines]
    cur = None
    for line in open(out, encoding='utf8'):
        if not line.strip():
            continue
        parts = line.split()
        word, off = parts[0], int(parts[1])
        sign = next((i for i, x in enumerate(parts) if x in ('+', '-') and i >= 3), None)
        if sign is None:
            lemma, tags = word, {word}
        else:
            lemma, tags = reading(parts[sign + 1:])
        if line[0] in ' \t' and cur is not None and cur[0] == word and cur[1] == off:
            cur[2].add(lemma)
            cur[3].update(tags)
            continue
        cur = [word, off, {lemma}, set(tags)]
        res[bisect.bisect_right(starts, off) - 1].append(cur)
    os.remove(inp)
    os.remove(out)
    return res


def write(dst, toks):
    with gzip.open(dst + '.part', 'wt', encoding='utf8', compresslevel=6) as f:
        for sent in toks:
            for w, _, lemmas, tags in sent:
                f.write('%s\t%s\t%s\n' % (w, '|'.join(sorted(lemmas)), '|'.join(sorted(tags))))
            f.write('\n')
    os.rename(dst + '.part', dst)


os.makedirs(OUT, exist_ok=True)
batch, articles = 0, []
with open(TEXT, encoding='utf8', errors='replace') as f:
    # None after the last line: the last batch is shorter than BATCH
    for line in itertools.chain(f, [None]):
        if line is not None:
            articles.append(line)
            if len(articles) < BATCH:
                continue
        elif not articles:
            break
        b, arts, articles = batch, articles, []
        batch += 1
        if b % NW != WORKER:
            continue
        dst = os.path.join(OUT, 'w%d_%06d.tsv.gz' % (WORKER, b))
        # done by any worker (the number of workers may change between the runs)
        if glob.glob(os.path.join(OUT, 'w*_%06d.tsv.gz' % b)):
            continue
        lines = [s for a in arts for s in sentences(a.split('\t', 1)[-1])]
        try:
            toks = mapost(lines, dst + '.tmp')
        except subprocess.CalledProcessError:
            # a crash: the articles one by one, the crashing ones are skipped
            toks = []
            for a in arts:
                ss = sentences(a.split('\t', 1)[-1])
                if not ss:
                    continue
                try:
                    toks += mapost(ss, dst + '.tmp')
                except subprocess.CalledProcessError:
                    print('crash', a.split('\t', 1)[0], flush=True)
        write(dst, toks)
        print(dst, len(lines), flush=True)
