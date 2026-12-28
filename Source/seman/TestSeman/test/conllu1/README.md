# Out-of-domain texts with a manual UD markup

Three texts outside SynTagRus with a gold markup in the conventions of UD Russian SynTagRus, to compare AOT seman and
Natasha on other genres. Not a ctest test (no `TestSemanMacro` for this folder). Only for the measurements: do not fix
seman on their sentences.

| set | text | sentences | gold relations | annotated by |
|---|---|---|---|---|
| `ded` | a news article of December 2026 about Ded Moroz of Veliky Ustyug (`text2026.txt`) | 97 | 1054 | Claude |
| `chekhov` | the first 100 sentences of Chekhov's "Ионыч" (az.lib.ru, `text_1898_ionych`) | 100 | 1025 | a subagent of Claude |
| `econ` | the first 100 sentences of the ruwiki article "Экономика (наука)" (2026-12-28, CC BY-SA) | 100 | 1213 | a subagent of Claude |

The files of a set: `SET.txt` (one sentence per line, razdel), `SET.conllu` (the gold), `SET.natasha.json` (Natasha,
`SyntagrusEval/natasha_parse.py`). The gold: the draft was the parse of Natasha, the part of speech and the head of
every token were checked by hand (`ded`: 161 tokens changed; `chekhov`: 409, `econ`: 274, punctuation not counted);
the relation labels (column 8) are Natasha's or `dep` and are not evaluated. Conventions checked in SynTagRus train:
a year "1979" is ADJ amod of "году"; "— сказал он" after a quotation is parataxis of the top of the quotation;
"миллионов", "тысяч" depend on the counted noun, "сотен" heads it; "можно" is VERB, "тоже" PART; a clause after a
colon depends on the clause before it. `text2026.txt`: the card of a link "Интервью Дмитрия Назарова ..." is not in
the sentences; `chekhov`: "--" is a dash; `econ`: headings and list items without a final punctuation mark dropped.

Run: `./run.sh`: seman of `build` of this RML on the three texts together (one set `conllu1`, 297 sentences), the
metric of `SyntagrusEval/evallib.py` (unlabeled undirected relations between content words), one line `conllu1` in
`SyntagrusEval/results.tsv`.

## Results (2026-12-28, RML 0ad3e58d)

| | P | R | F1 |
|---|---|---|---|
| AOT seman | 0.862 | 0.796 | 0.828 |
| Natasha | 0.845 | 0.825 | 0.835 |

3292 gold relations. SynTagRus heldout2 at the same time: seman 0.815, Natasha 0.804.

## A disagreement (recorded at the user's request)

Claude disagreed with two decisions of the user; the user did not believe in either bias:
1. The drafts are Natasha's: an error of Natasha missed by the annotator counts for Natasha. Claude proposed a draft
   by a third parser trained on SynTagRus (UDPipe, Stanza). A sign of it may be `ded`: Claude changed 161 of 1805
   tokens of the draft, the subagent 274 of 2040 in `econ` (punctuation not counted): either Claude missed errors of
   Natasha or the subagent was stricter.
2. The LexAssocPMI pairs of seman (`Dicts/SemanPMI`) come from the first 200 (then 400) sentences of every Flibusta
   book, likely with "Ионыч", and from ruwiki (tagged 2026-12-28) with the article of `econ`. Claude proposed sentences
   after the 400th and no ruwiki pairs while the sets are used.
