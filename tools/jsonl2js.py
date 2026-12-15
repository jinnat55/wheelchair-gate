#!/usr/bin/env python3
"""Convert a wc_run.jsonl (from the QNX run) into web/data/qnx_run.js."""
import json, re, sys
src, dst, label = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else "REAL QNX RUN")
ev = [json.loads(re.sub(r'-?nan|-?inf', '0', l)) for l in open(src) if l.strip().startswith("{")]
open(dst, "w").write("window.WC_DATA=" + json.dumps({"label": label, "events": ev}) + ";\n")
print(len(ev), "events ->", dst)
