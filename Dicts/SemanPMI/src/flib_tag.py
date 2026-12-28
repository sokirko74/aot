"""flib_tag.py WORKER NWORKERS OUTDIR [NSENT [SKIP]]: NSENT sentences after the first SKIP of the Flibusta books (TEI, every NWORKERS-th
file starting from WORKER) through TestMapost; writes OUTDIR/wWORKER_BATCH.tsv: a token per line "word TAB lemma TAB
tag" (tag as in ngram_aot.py: POS_cases of the homonyms left by mapost, a lemma for function words), an empty line
between sentences. Batches of BATCH books; a batch that is done is not redone (restart-safe)."""
import glob, gzip, os, re, subprocess, sys, html, collections

WORKER, NW, OUT = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
NSENT = int(sys.argv[4]) if len(sys.argv) > 4 else 200
SKIP = int(sys.argv[5]) if len(sys.argv) > 5 else 0
BATCH = 50
HOME = os.path.expanduser('~/rml_mapost')
TEI = '/mnt/sdb/flibusta/build/tei2'
FUNC_POS = {'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД'}
POSES = {'С', 'П', 'Г', 'МС', 'МС-П', 'МС-ПРЕДК', 'Н', 'ПРЕДЛ', 'СОЮЗ', 'ЧАСТ', 'МЕЖД', 'ЧИСЛ', 'ЧИСЛ-П', 'ИНФИНИТИВ',
         'ПРИЧАСТИЕ', 'ДЕЕПРИЧАСТИЕ', 'КР_ПРИЛ', 'КР_ПРИЧАСТИЕ', 'ПРЕДК', 'ВВОДН', 'ФРАЗ'}
CASES = ['им', 'рд', 'дт', 'вн', 'тв', 'пр', 'зв']
SENT_RE = re.compile(r'(?<=[.!?…])\s+(?=[«"„(—–-]?\s*[А-ЯЁA-Z0-9])')


def sentences(path):
    try:
        txt = gzip.open(path, 'rt', encoding='utf8', errors='replace').read()
    except Exception:
        return []
    i = txt.find('<body>')
    txt = txt[i + 6:] if i >= 0 else txt
    txt = html.unescape(re.sub(r'<[^>]+>', ' ', txt))
    res = []
    for par in txt.split('\n'):
        par = ' '.join(par.split())
        if len(par) < 2:
            continue
        for s in SENT_RE.split(par):
            if len(s.split()) >= 2 and re.search('[а-яё]', s):
                res.append(s)
                if len(res) >= SKIP + NSENT:
                    return res[SKIP:]
    return res[SKIP:]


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
    subprocess.run([HOME + '/bin/TestMapost', '--language', 'Russian', '--input-file', inp, '--output-file', out],
                   check=True, env=dict(os.environ, RML=HOME + '/RML', LD_LIBRARY_PATH=HOME + '/lib'),
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    starts, p = [], 0
    for l in lines:
        starts.append(p)
        p += len(l) + 1
    import bisect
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


files = sorted(glob.glob(TEI + '/*/*.xml.gz'))[WORKER::NW]
os.makedirs(OUT, exist_ok=True)
for b in range(0, len(files), BATCH):
    dst = os.path.join(OUT, 'w%d_%06d.tsv' % (WORKER, b // BATCH))
    if os.path.exists(dst):
        continue
    books = [(f, sentences(f)) for f in files[b:b + BATCH]]
    lines = [s for _, ss in books for s in ss]
    if not lines:
        continue
    try:
        toks = mapost(lines, dst + '.tmp')
    except subprocess.CalledProcessError:
        # TestMapost crashed on some book: process the books one by one, keep the crashing ones for debugging
        toks, lines = [], []
        for f, ss in books:
            if not ss:
                continue
            try:
                toks += mapost(ss, dst + '.tmp')
                lines += ss
            except subprocess.CalledProcessError:
                os.makedirs(os.path.join(OUT, '..', 'crashes'), exist_ok=True)
                open(os.path.join(OUT, '..', 'crashes', os.path.basename(f) + '.txt'), 'w', encoding='utf8').write('\n'.join(ss) + '\n')
                print('crash', f, flush=True)
                for x in (dst + '.tmp.in', dst + '.tmp.out'):
                    if os.path.exists(x):
                        os.remove(x)
    with open(dst + '.part', 'w', encoding='utf8') as f:
        for sent in toks:
            for w, _, lemmas, tags in sent:
                f.write('%s\t%s\t%s\n' % (w, '|'.join(sorted(lemmas)), '|'.join(sorted(tags))))
            f.write('\n')
    os.rename(dst + '.part', dst)
    print(dst, len(lines), flush=True)
