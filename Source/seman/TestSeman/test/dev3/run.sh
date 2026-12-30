#!/bin/bash
# run.sh: dev3 (100 sentences of Russian Wikinews, May 2026, see README.md): the files of this folder are copied to
# $SYNTAGRUS_EVAL_DATA (~/data/syntag_rus/eval) and SyntagrusEval/run.sh dev3 runs seman, Natasha (dev3.natasha.json
# is stored here) and evaluate.py (one line "dev3" in results.tsv); the losses: SyntagrusEval/losses.py 40 dev3
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
DATA=${SYNTAGRUS_EVAL_DATA:-$HOME/data/syntag_rus/eval}
cp "$HERE/dev3.txt" "$HERE/dev3.conllu" "$HERE/dev3.natasha.json" "$DATA/"
"$HERE/../../../SyntagrusEval/run.sh" dev3
