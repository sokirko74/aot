# dev3: Russian Wikinews, May 2026

A working set outside SynTagRus (since 2026-12-30): its errors are looked at and fixed, as on dev2
(`SyntagrusEval/losses.py 40 dev3`). The control sets are `test/conllu1` and heldout2 (do not look at them).

The text: the first 100 sentences (razdel, 1842 words) of five articles of Russian Wikinews, in this order:

| article (ru.wikinews.org) | revision | sentences |
|---|---|---|
| Четыре года обещаний: как казахстанские чиновники не могут договориться с Sony о PS Store | 17982579 | 55 |
| Водитель получил штраф на трассе Шымкент — Тараз и нашёл разные номера камер в документах | 17979631 | 33 |
| Москва объявила перемирие на 8 и 9 мая, Киев ответил «режимом тишины» раньше | 17966695 | 12 of 18 |

License: Creative Commons Attribution 4.0 (CC BY 4.0, the license of ru.wikinews.org). Authors: the contributors of
Wikinews (the history of the pages above); the articles cite Polites News (Мадина Ахметова, Руслан Яковлев,
5-6 May 2026). Changes: the date lines, the headings, the "Источники" sections and the lines without a final
punctuation mark are dropped, a space is put after a sentence end glued to the next sentence ("правду».Объявление").

Files: `dev3.txt` (one sentence per line), `dev3.conllu` (the gold in the conventions of UD SynTagRus),
`dev3.natasha.json` (Natasha, `SyntagrusEval/natasha_parse.py`). The gold: the draft was the parse of Natasha, the part
of speech and the head of every token were checked by a subagent of Claude; the relation labels (column 8) are
Natasha's or `dep` and are not evaluated.

Run: `./run.sh` copies the files to `~/data/syntag_rus/eval` and runs `SyntagrusEval/run.sh dev3` (one line `dev3` in
`SyntagrusEval/results.tsv`).
