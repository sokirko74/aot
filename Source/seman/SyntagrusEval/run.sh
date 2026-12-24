#!/bin/bash
# run.sh SET (dev or heldout): seman of this RML (its build folder) on SET.txt, Natasha if its output is missing,
# then evaluate.py SET. The data: $SYNTAGRUS_EVAL_DATA (~/data/syntag_rus/eval), made by make_sets.py.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SET=$1
RML_DIR=$(cd "$HERE/../../.." && pwd)
DATA=${SYNTAGRUS_EVAL_DATA:-$HOME/data/syntag_rus/eval}
export RML=$RML_DIR
W=$(mktemp -d); cp "$DATA/$SET.txt" "$W/$SET.txt"
(cd "$W" && "$RML_DIR/build/Source/seman/TestSeman/TestSeman" --word-numbers --input-file-mask "$W/$SET.txt" >/dev/null 2>&1)
mv "$W/$SET.txt.seman" "$DATA/$SET.seman.json"; rm -rf "$W"
if [ ! -f "$DATA/$SET.natasha.json" ]; then
    # pip install natasha into $DATA/natenv first
    OMP_NUM_THREADS=1 "$DATA/natenv/bin/python" -I "$HERE/natasha_parse.py" "$DATA/$SET.txt" "$DATA/$SET.natasha.json"
fi
python3 -I "$HERE/evaluate.py" "$SET"
