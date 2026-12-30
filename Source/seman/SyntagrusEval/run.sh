#!/bin/bash
# run.sh SET (dev2, dev1, heldout2; dev3 by TestSeman/test/dev3/run.sh): seman of this RML (its build folder) on SET.txt in $JOBS processes (8,
# parallel_seman.py), Natasha if its output is missing, then evaluate.py SET. The data: $SYNTAGRUS_EVAL_DATA (~/data/syntag_rus/eval), made by make_sets.py.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); SET=$1
RML_DIR=$(cd "$HERE/../../.." && pwd)
DATA=${SYNTAGRUS_EVAL_DATA:-$HOME/data/syntag_rus/eval}
export RML=$RML_DIR
python3 -I "$HERE/parallel_seman.py" "$RML_DIR/build/Source/seman/TestSeman/TestSeman" "$DATA/$SET.txt" \
    "$DATA/$SET.seman.json" "${JOBS:-8}"
if [ ! -f "$DATA/$SET.natasha.json" ]; then
    # pip install natasha into $DATA/natenv first
    OMP_NUM_THREADS=1 "$DATA/natenv/bin/python" -I "$HERE/natasha_parse.py" "$DATA/$SET.txt" "$DATA/$SET.natasha.json"
fi
python3 -I "$HERE/evaluate.py" "$SET"
