"""merge.py OUT IN...: sums the harvest2 files over the relation label ("head TAB prep TAB dep TAB count"), the variants
of a preposition are one ("об", "обо" -> "о"), the pairs seen once are dropped."""
import sys, collections
PREP = {'об': 'о', 'обо': 'о', 'во': 'в', 'со': 'с', 'ко': 'к', 'ото': 'от', 'изо': 'из', 'надо': 'над', 'подо': 'под',
        'передо': 'перед', 'безо': 'без', 'предо': 'пред', 'черезо': 'через'}
cnt = collections.Counter()
for f in sys.argv[2:]:
    for line in open(f, encoding='utf8'):
        rel, h, p, d, c = line.rstrip('\n').split('\t')
        cnt[(h.replace('Ё', 'Е'), PREP.get(p, p), d.replace('Ё', 'Е'))] += int(c)
with open(sys.argv[1], 'w', encoding='utf8') as f:
    for (h, p, d), c in sorted(cnt.items()):
        if c > 1:
            f.write('%s\t%s\t%s\t%d\n' % (h, p, d, c))
