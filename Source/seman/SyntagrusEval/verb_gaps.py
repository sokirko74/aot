"""verb_gaps.py [N]: the complements of the verbs of SynTagRus train (obj, iobj, xcomp, ccomp) that the ROSS article of
the verb (or of its aspect pair, ASP.txt) does not have; without an article seman takes +ПЕР_ГЛАГ (В, Т) or
+НП_ГЛАГ. Prints the verb-slot pairs with more than N uncovered uses; writes verb_gaps.tsv."""
import glob, os, re, collections, sys
N = int(sys.argv[1]) if len(sys.argv) > 1 else 3
CASE = {'Nom': 'И', 'Gen': 'Р', 'Dat': 'Д', 'Acc': 'В', 'Ins': 'Т', 'Loc': 'П', 'Par': 'Р'}
def norm(s): return s.lower().replace('ё', 'е')

# ROSS: the set of slots of each title (all senses)
slots = collections.defaultdict(set)
title = None
for l in open(os.path.expanduser('~/proj/RML/Dicts/Ross/ross.txt'), encoding='utf-8'):
    m = re.match(r'TITLE *= *(.*)$', l)
    if m:
        title = norm(m.group(1).strip()); slots[title]; in_gf = False; continue
    m = re.match(r'(\S+) *=+ *(.*)$', l)
    if m:
        in_gf = re.fullmatch(r'GF\d+(\(\d+\))?', m.group(1)) is not None
        body = m.group(2)
    elif in_gf:
        body = l.strip()
    else:
        continue
    if not in_gf:
        continue
    body = re.sub(r'^\d+\s+', '', body.strip())
    if 'ПРИД_ПР' in body or 'что+ГГ' in body or 'прям_речь' in body or 'чтобы+ГГ' in body:
        slots[title].add('ПРИД')
    if re.search(r'\bинф\b|\bINF\b', body):
        slots[title].add('инф')
    m = re.search(r':\s*(\S+)', body)
    if m:
        v = m.group(1)
        if re.fullmatch(r'[ИРДВТП]', v):
            slots[title].add(v)
        elif '+' in v:
            slots[title].add(norm(v))
pair = collections.defaultdict(set)
for l in open(os.path.expanduser('~/proj/RML/Dicts/SrcBinDict/ASP.txt'), encoding='utf-8'):
    p = l.strip().split('\t')
    if len(p) == 2:
        a, b = (norm(x) for x in p); pair[a].add(b); pair[b].add(a)
def verb_slots(lem):
    titles = [t for t in [lem] + sorted(pair[lem]) if t in slots]
    if not titles:
        return None
    r = set()
    for t in titles: r |= slots[t]
    return r

uses = collections.Counter(); gaps = collections.Counter(); exm = {}
for f in sorted(glob.glob(os.path.expanduser('~/data/UD_Russian-SynTagRus/*train*.conllu'))):
    for b in open(f, encoding='utf-8').read().split('\n\n'):
        lines = b.split('\n')
        text = next((l[9:] for l in lines if l.startswith('# text = ')), '')
        toks = [l.split('\t') for l in lines if l and l[0] != '#']
        toks = [t for t in toks if t[0].isdigit()]
        deps = collections.defaultdict(list)
        for t in toks: deps[t[6]].append(t)
        for t in toks:
            if t[3] != 'VERB': continue
            lem = norm(t[2])
            for d in deps[t[0]]:
                rel = d[7].split(':')[0]
                if rel not in ('obj', 'iobj', 'xcomp', 'ccomp'): continue
                if rel == 'ccomp': need = 'ПРИД'
                elif rel == 'xcomp':
                    if d[3] == 'VERB' and 'VerbForm=Inf' in d[5]: need = 'инф'
                    else: continue   # xcomp of a noun or an adjective (стать врачом): skip
                else:
                    prep = [x for x in deps[d[0]] if x[7] == 'case']
                    cm = re.search(r'Case=(\w+)', d[5])
                    if not cm: continue
                    c = CASE.get(cm.group(1))
                    need = norm(prep[0][2]) + '+' + c if prep else c
                    # the genitive of negation or of a quantity ("не видел танков", "составляет 0,3 мм") is the
                    # accusative slot for seman
                    if need == 'Р' and rel == 'obj':
                        neg = any(norm(x[2]) == 'не' for x in deps[t[0]]) or \
                              any(norm(x[2]) in ('не', 'ни') for x in deps[d[0]])
                        quant = any(x[7].startswith('nummod') or x[3] == 'NUM' for x in deps[d[0]]) or d[3] == 'NUM'
                        if neg or quant:
                            need = 'В'
                uses[(lem, need)] += 1
                vs = verb_slots(lem)
                covered = (vs is not None and need in vs) or (vs is None and need in ('В', 'Т'))
                if not covered:
                    gaps[(lem, need)] += 1
                    exm.setdefault((lem, need), text)
res = sorted(((c, k) for k, c in gaps.items() if c > N), reverse=True)
with open(os.environ.get('VERB_GAPS_TSV', 'verb_gaps.tsv'), 'w', encoding='utf-8') as out:
    out.write('verb\tslot\tuncovered\thas_article\texample\n')
    for c, (lem, need) in res:
        out.write(f"{lem}\t{need}\t{c}\t{int(verb_slots(lem) is not None)}\t{exm[(lem, need)]}\n")
print('verb-slot pairs uncovered >', N, ':', len(res), '; uses:', sum(c for c, _ in res))
art = sum(c for c, (l, n) in res if verb_slots(l) is not None)
print('  of them the verb has an article:', sum(1 for c, (l, n) in res if verb_slots(l) is not None), 'pairs,', art, 'uses')
for c, (lem, need) in res[:50]:
    print(f"{c:5} {lem:18} {need:8} {'art' if verb_slots(lem) is not None else '-':4} {exm[(lem, need)][:90]}")
