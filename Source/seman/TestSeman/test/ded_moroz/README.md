# A fresh news article with a manual UD markup

An out-of-domain check of seman against Natasha: a random news article of December 2026 about Ded Moroz of Veliky
Ustyug, not from SynTagRus. It is not a ctest test (no `TestSemanMacro` for this folder).

- `text2026.txt`: the article as it was taken (the card of a link "Интервью Дмитрия Назарова и Ольги Васильевой ...
  3 года назад" is not in the sentences).
- `ded.txt`: 97 sentences, one per line (razdel of Natasha).
- `ded.conllu`: the manual markup in the conventions of UD SynTagRus (1805 tokens, 1054 relations between content
  words): the parts of speech and the heads were checked by hand for every token; the relation labels (column 8) are
  Natasha's and were not checked (`dep` where a head was changed), the evaluation does not use them.
- `ded.natasha.json`: the output of Natasha (`SyntagrusEval/natasha_parse.py`).

How the markup was made (2026-12-28): the draft was the parse of Natasha; every sentence was checked, 161 heads or parts
of speech were changed. Conventions checked in SynTagRus train: a year "1979" is ADJ amod of "году"; "— сказал он"
after a quotation is parataxis of the top of the quotation; "миллиардов" depends on "рублей"; a clause after a colon
depends on the clause before it. Since the draft was Natasha's, a missed error of Natasha counts for Natasha: its score
is rather an upper bound.

Results (2026-12-28, RML 044d9c6a): AOT seman P 0.874, R 0.793, F1 0.831; Natasha P 0.904, R 0.876, F1 0.890 (on the
SynTagRus heldout at the same commit: seman 0.804, Natasha 0.793). Seman loses more than Natasha on obl, nmod, conj,
advmod, appos, parataxis and acl (appositions, coordination, parenthetical insertions, participial phrases, quotations).

To evaluate (`evaluate.py` adds a line to `SyntagrusEval/results.tsv`, remove it):

    D=$(mktemp -d); cp ded.txt ded.conllu ded.natasha.json $D
    cd ../../../SyntagrusEval
    python3 -I parallel_seman.py $RML/build/Source/seman/TestSeman/TestSeman $D/ded.txt $D/ded.seman.json 8
    SYNTAGRUS_EVAL_DATA=$D python3 -I evaluate.py ded
