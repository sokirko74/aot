# AOT seman vs Natasha on SynTagRus

The scripts are here, the data are in `$SYNTAGRUS_EVAL_DATA` (`~/data/syntag_rus/eval`): the sets, the outputs of
seman and Natasha, the venv of Natasha (`python3 -m venv natenv; natenv/bin/pip install natasha`).

The sets (`make_sets.py`, from `~/data/UD_Russian-SynTagRus/ru_syntagrus-ud-test.conllu`):

- `dev1`: the first 200 sentences of the test (2961 words). Its errors were looked at from 2026-12-21 to 2026-12-26
  (dev F1 0.785 -> 0.893, heldout only 0.745 -> 0.791: the fixes were fitted to it), now a regression set:
  `dev1.seman.ref.json` is the output of seman at RML 907388bf, compare a new output with it.
  The lines `dev` of `results.tsv` are this set.
- `heldout`: the next 1000 sentences (13050 words). Retired on 2026-12-28 (measured after almost every series of
  fixes, F1 0.745 -> 0.804): kept for the history of `results.tsv`, not measured any more.
- `heldout2`: the last 1000 sentences of the test (7800-8800, 11666 words), since 2026-12-28 instead of `heldout`.
  Only for the measurements and only on request: do not look at its sentences, do not run `losses.py` on it.
  First measurement (RML ec2d5510): seman P 0.860 R 0.775 F1 0.815, Natasha 0.804 (2 sentences failed in seman).
- `dev2`: the next 200 sentences (2670 words), since 2026-12-26. We look at its errors (`losses.py`).
  At RML 907388bf: seman P 0.819 R 0.726 F1 0.769, Natasha 0.808.

Run: `./run.sh dev2`, `./run.sh dev1`, `./run.sh heldout2` (seman of the `build` folder of this RML, `TestSeman --word-numbers`
in `$JOBS` processes, 8 by default, `parallel_seman.py`: the same output as one process; Natasha only if
`SET.natasha.json` is missing, its venv is `natenv`). Every run appends a line to `results.tsv`:
date, set, RML commit (`+` = uncommitted changes), seman P, R, F1, Natasha F1.

The metric (`evallib.py`): unlabeled relations between content words (NOUN PROPN VERB ADJ ADV NUM PRON DET INTJ),
undirected, because the direction of a semantic relation is often not syntactic. The conventions of seman are
converted to UD: a coordination node (MUA) -> the first member heads the others; a copula node (Copul) -> the copula
verb; the copula "быть" and the zero copula ("ЕСТЬ" with F-ACT and S-ACT) -> the nominal predicate (S-ACT), as "cop" of
UD (the existential "быть" has no F-ACT and stays a verb); an analytical form ("БЫЛИ-НАМЕЧЕНЫ") covers both words; the lexical functions (Oper1 РОЛЬ -> ИГРАЮТ) count
as relations. The relation names are not compared. A token of a system for several gold tokens ("ИТ-предприятий" for
"ИТ", "-", "предприятий") covers all of them, for both systems. A prepositional oborot of AOT that is a free phrase
in SynTagRus ("в середине века": TIME ПАЛО -> ВЕКА with the preposition "в середине") is converted to UD: the head word
of the oborot ("середине") takes the relation of the host and heads the node; the closed list `FREE_OBOROTS` (92
oborots) is taken from the train part of SynTagRus (free in at least 80% of the uses). A chain of adjacent
circumstances (SPECIF of BuildCircumsChains, "в 1794 году в Мадрасе") is converted to UD: every member depends on the
host of the first one; a chain started by an adverb ("уже в 1512 году") is kept, UD attaches it either way. A chain
of coordinated clauses (AND, ISCONNECTED: "сбит, взлетели и рассыпались") is converted in the same way: every conjunct
depends on the first one, as "conj" of UD. The "то" of "о том, что" that seman deletes (TryClauseCHTO_TOT_Dop: МИФ
-THEME-> ЗАВОЮЮТ) is put back between the host and the clause, as in UD (том -> миф, завоюют -> том). The
additional relations of seman (the implied subject of an adverbial participle, a participle or an infinitive:
"находясь -> Армения", "предоставлять -> компания") are printed in `aux_relations` by TestSeman, they are not edges
of the tree and are not counted. The garbage collector of seman (`GetGarbageRelations`, 2026-12-30) hangs a word
without a host on the top of its clause (a genitive on the nearest noun before it): `garbage_relations`, not edges of
the semantic graph (not translated), counted as edges, since in UD every word has a head (dev2 0.803 -> 0.810).

## The deadline

2026-12-21: the user set a deadline of two months (2027-02-21) for the seman project, with a checkpoint in a month
(2027-01-21). At the checkpoint: the F1 gain on heldout (heldout2 since 2026-12-28) and how many fixes went into the dictionaries vs. new
weights or small rules in the code. If heldout F1 grows by less than ~0.02 in a month or the fixes go into weights,
consider the fork: a neural parser for the syntax and AOT seman as the explanation layer.

## Baseline (2026-12-21, RML 132e69b2)

| set | seman P | seman R | seman F1 | Natasha F1 |
|---|---|---|---|---|
| dev | 0.851 | 0.729 | 0.785 | 0.880 |
| heldout | 0.822 | 0.681 | 0.745 | 0.790 |
