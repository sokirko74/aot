"""make_table.py PAIRS OUT_GZ: the table of Dicts/SemanPMI from the merged pairs of merge.py ("head TAB prep TAB dep TAB
count"): N = all the pairs; H = a head lemma with its count; D = a preposition and a dependent lemma with its count
(the marginals >= 20); P = a pair with count >= 3 whose marginals are >= 20; the lines are sorted."""
import sys, gzip, collections
PAIRS, OUT = sys.argv[1], sys.argv[2]
ch, cd, rows, N = collections.Counter(), collections.Counter(), [], 0
for line in open(PAIRS, encoding='utf8'):
    h, p, d, c = line.rstrip('\n').split('\t')
    c = int(c)
    ch[h] += c
    cd[(p, d)] += c
    N += c
    if c >= 3:
        rows.append((h, p, d, c))
out = ['N\t%d' % N]
out += sorted('H\t%s\t%d' % (h, c) for h, c in ch.items() if c >= 20)
out += sorted('D\t%s\t%s\t%d' % (p, d, c) for (p, d), c in cd.items() if c >= 20)
out += ['P\t%s\t%s\t%s\t%d' % r for r in sorted(rows) if ch[r[0]] >= 20 and cd[(r[1], r[2])] >= 20]
with gzip.open(OUT, 'wt', encoding='utf8', compresslevel=9) as f:
    f.write('\n'.join(out) + '\n')
