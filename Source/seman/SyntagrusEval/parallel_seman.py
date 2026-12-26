"""parallel_seman.py TESTSEMAN INPUT_TXT OUTPUT_JSON [JOBS]: TestSeman --word-numbers on the sentences of INPUT_TXT
(one per line) in JOBS processes (default 8). The sentences are dealt round-robin (a few long sentences take most
of the time), the outputs are merged back in the input order."""
import json, os, subprocess, sys, tempfile

testseman, src, dst = (os.path.abspath(x) for x in sys.argv[1:4])
jobs = int(sys.argv[4]) if len(sys.argv) > 4 else 8
lines = open(src, encoding="utf-8").read().splitlines()
jobs = max(1, min(jobs, len(lines)))
with tempfile.TemporaryDirectory() as w:
    procs = []
    for k in range(jobs):
        part = os.path.join(w, f"part{k}.txt")
        open(part, "w", encoding="utf-8").write("\n".join(lines[k::jobs]) + "\n")
        log = open(os.path.join(w, f"part{k}.log"), "w")
        # every process in its own folder: TestSeman writes its log to the current folder
        d = os.path.join(w, f"d{k}")
        os.mkdir(d)
        procs.append((subprocess.Popen([testseman, "--word-numbers", "--input-file-mask", part], cwd=d,
                                       stdout=log, stderr=subprocess.STDOUT), part))
    parts = []
    for p, part in procs:
        if p.wait() != 0:
            sys.exit(f"TestSeman failed on {part}")
        parts.append(json.load(open(part + ".seman", encoding="utf-8")))
    merged = [parts[i % jobs][i // jobs] for i in range(len(lines))]
    json.dump(merged, open(dst, "w", encoding="utf-8"), ensure_ascii=False, indent=4)
