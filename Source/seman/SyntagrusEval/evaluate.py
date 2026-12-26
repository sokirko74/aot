"""evaluate.py SET [SEMAN_JSON]: SET is dev2, dev1 or heldout; prints P/R/F1 of seman and Natasha and appends to results.tsv"""
import sys, os, json, datetime, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from evallib import read_gold, seman_pairs, natasha_pairs, score
here = os.path.dirname(os.path.abspath(__file__))
DATA = os.environ.get("SYNTAGRUS_EVAL_DATA", os.path.expanduser("~/data/syntag_rus/eval"))
name = sys.argv[1]
sem_path = sys.argv[2] if len(sys.argv) > 2 else os.path.join(DATA, name + ".seman.json")
golds = read_gold(os.path.join(DATA, name + ".conllu"))
sem = json.load(open(sem_path))
nat = json.load(open(os.path.join(DATA, name + ".natasha.json")))
assert len(sem) == len(golds) == len(nat), (len(sem), len(golds), len(nat))
sp, errors = seman_pairs(sem, golds)
rs, rn = score(sp, golds), score(natasha_pairs(nat, golds), golds)
print(f"{name}: {len(golds)} sentences, {rs['gold']} gold relations, seman errors {errors}")
for who, r in (("AOT seman", rs), ("Natasha", rn)):
    print(f"  {who:10} relations {r['relations']:5}  P {r['P']:.3f}  R {r['R']:.3f}  F1 {r['F1']:.3f}")
rml = os.path.join(here, "..", "..", "..")
commit = subprocess.run(["git", "-C", rml, "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()
dirty = subprocess.run(["git", "-C", rml, "status", "--porcelain", "--untracked-files=no", "--ignore-submodules"],
                       capture_output=True, text=True).stdout.strip()
with open(os.path.join(here, "results.tsv"), "a") as f:
    f.write(f"{datetime.date.today()}\t{name}\t{commit}{'+' if dirty else ''}\t{rs['P']:.3f}\t{rs['R']:.3f}\t{rs['F1']:.3f}\t{rn['F1']:.3f}\n")
