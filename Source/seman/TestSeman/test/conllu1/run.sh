#!/bin/bash
# run.sh: seman of this RML (its build folder) on all the hand-annotated texts of this folder together (ded, chekhov,
# econ as one set "conllu1"), P/R/F1 of seman and Natasha by SyntagrusEval/evaluate.py, one line appended to
# SyntagrusEval/results.tsv. The outputs of Natasha are stored here (SET.natasha.json), seman runs in $JOBS processes.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
RML_DIR=$(cd "$HERE/../../../../.." && pwd)
EVAL="$RML_DIR/Source/seman/SyntagrusEval"
export RML=$RML_DIR
SETS="ded chekhov econ"
DATA=$(mktemp -d)
trap 'rm -rf "$DATA"' EXIT
for s in $SETS; do
    cat "$HERE/$s.txt" >> "$DATA/conllu1.txt"
    cat "$HERE/$s.conllu" >> "$DATA/conllu1.conllu"
done
python3 -I -c 'import json, sys; json.dump([x for f in sys.argv[2:] for x in json.load(open(f))], open(sys.argv[1], "w"), ensure_ascii=False)' \
    "$DATA/conllu1.natasha.json" $(for s in $SETS; do echo "$HERE/$s.natasha.json"; done)
python3 -I "$EVAL/parallel_seman.py" "$RML_DIR/build/Source/seman/TestSeman/TestSeman" "$DATA/conllu1.txt" \
    "$DATA/conllu1.seman.json" "${JOBS:-8}" > /dev/null
SYNTAGRUS_EVAL_DATA=$DATA python3 -I "$EVAL/evaluate.py" conllu1
