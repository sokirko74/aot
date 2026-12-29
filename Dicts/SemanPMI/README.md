# SemanPMI: head-dependent pairs of Flibusta for the seman weight LexAssocPMI

`pmi_pairs.tsv.gz` is the table; seman reads the automaton `pmi_pairs.automat` built from it by
`Source/dicts/PmiAutomGen` (the target `SemanPMI` of BUILD_DICTS, by hand: `PmiAutomGen pmi_pairs.tsv.gz
pmi_pairs.automat`; 26 s, 24 MB, not in git): the key `RML_SEMAN_PMI` of `Bin/rml.ini`; an environment variable
`RML_SEMAN_PMI` overrides it (an automaton of another table), an empty one switches the weight off. The automaton
(`SemanLib/lex_assoc_format.h`, a CMorphAutomat as the morphology) keeps the marginals in steps of 5% and the PMI of a
pair in 10 steps of 0.6 (dev2 and dev1 unchanged against the exact PMI); a lemma with a Latin letter, a digit or
another char out of the Russian alphabet is not in it (5308 of 3M keys). The start of TestSeman with the table:
2.72 s and 602 MB (unordered_map of strings), 0.92 s and 315 MB (64-bit hashes), 0.30 s and 237 MB (the automaton,
2026-12-29). The weight `LexAssocPMI` (0.3) adds
`-10 * clip(PMI, -3, 3)` for every relation of a tree, `PMI = log((c + 0.5) / (E + 0.5))`, `E = c(head) * c(prep,
dep) / N`; the host of a relation is the syntactic one (`IsSyntacticDependentForPMI`), not the source of the semantic
relation; a positive PMI needs c >= 5 (otherwise 0); only a content dependent that is not an interrogative adverb
counts (an excluded host would win over the negative PMI of the others). 2026-12-28: dev2 F1 0.782 -> 0.787, dev1
0.896 -> 0.897.

The lines (sorted): `N total`, `H head count`, `D prep dep count` (prep is empty without a preposition), `P head prep
dep count`; lemmas of aot (upper case, Ё -> Е), the variants of a preposition are one ("об" -> "о").

## How it was made (src/)

1. `flib_tag.py WORKER NWORKERS OUTDIR`: the first 200 sentences of every Flibusta book (TEI on migalka,
   /mnt/sdb/flibusta/build/tei2, 175651 books, 33.9M sentences) through TestMapost; a token per line "word lemma tags".
   `flib_tag.py WORKER NWORKERS OUTDIR NSENT SKIP` takes NSENT sentences after the first SKIP ones (the second pass
   on 2026-12-28: `200 200`, the sentences 201-400). `wiki_tag.py WORKER NWORKERS OUTDIR TESTMAPOST`: the same for
   ruwiki (~/data/ruwiki/ruwiki_text.txt or $WIKI_TEXT; the stress marks removed, the reference boilerplate dropped,
   gzipped output); not used in the table yet.
2. `harvest.py learn:rules.json ...` (with `ngram_aot.py`): n-gram rules (up to 5 tags of AOT, an edge j <- h that holds
   in >= 95% of >= 20 occurrences in SynTagRus train) -> `rules_20_095.json`.
3. `harvest2.py rules_20_095.json OUTDIR h0.tsv 0 4`: the rules applied to the tagged sentences, the preposition (a
   "case" edge) folded into its noun; it reads `*.tsv` and `*.tsv.gz`.
4. `merge.py pairs.tsv h*.tsv`: the sum over the relation labels, the pairs seen once dropped (75.6M edges).
5. `make_table.py pairs.tsv pmi_pairs.tsv.gz`: the pairs with count >= 3 and marginals >= 20.
6. `PmiAutomGen pmi_pairs.tsv.gz pmi_pairs.automat` (BUILD_DICTS does it).

## Paused (2026-12-29)

Nothing more was gained, the table stays Flibusta-200 with the weight 0.3. Tried (dev2 / dev1 F1, the table above:
0.800 / 0.899 before RML 59033a5d):
- bigger tables: Flibusta-400 (+ the sentences 201-400, 4.4M pairs) 0.798 / 0.898, ruwiki (4.1M) 0.799 / 0.898, both
  (6.9M) 0.798 / 0.898;
- the weight 0.4-1.0: 0.798-0.801 / 0.896-0.899 (noise), 1.0 breaks 01.simple ("Это худший день в моей жизни": ЭТО
  -LOK-> ЖИЗНИ, "предписывает гражданам платить": ПЛАТИТЬ -ADR-> ГРАЖДАНАМ);
- a negative PMI only if E >= 5 or E > 10: no gain, E > 10 breaks 04.comparative.
Fixed (59033a5d): a copula with F-ACT and S-ACT is its predicate (no pairs "БЫТЬ -> ADJ"), the preposition of the host
is not the preposition of a pair.

The main defect: the pairs "noun -> prepositional group" are almost not harvested ("КОМНАТА в ...": 0 of 118k pairs
of "КОМНАТА"): the rules need 95%, a PP after a noun goes to it in 77% in SynTagRus train even at the start of a
sentence ("Цена на нефть ...", 236 of 307; to the verb 49: "Мир со страхом наблюдал"). An unseen pair with a
frequent noun is negative ("КОМНАТА в МОСКВА" E = 7.9, -2.8), with a rare one about 0 ("ПОДМОСКОВЬЕ в МОСКВА"), so a
PP is pushed away from frequent nouns (dev2 №191, "день в моей жизни" with 1.0). Next step, if any: harvest these
pairs (a rule below 95% or another parser) or do not count PMI for "noun -> PP".
