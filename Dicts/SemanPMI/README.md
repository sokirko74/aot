# SemanPMI: head-dependent pairs of Flibusta for the seman weight LexAssocPMI

`pmi_pairs.tsv.gz` is read by seman (`SemanLib/lex_assoc.cpp`): the key `RML_SEMAN_PMI` of `Bin/rml.ini`; an environment
variable `RML_SEMAN_PMI` overrides it, an empty one switches the weight off. The weight `LexAssocPMI` (0.3) adds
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
