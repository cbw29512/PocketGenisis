#!/usr/bin/env python3
"""Build traceability_matrix.csv for the PocketGenesis consolidation review.
Inputs: the repo (requirement text + line numbers parsed live), header->profile
membership computed with `g++ -MM` per profile, header->tests by include/namespace
grep, and the curated mapping below (implementation, status, gap, plan step).
Statuses follow docs/FULL_PROJECT_HANDOFF.md section 6:
Not implemented / Partial / Implemented unverified / Verified / Blocked.
Evidence: R = ran this session (tests/harness/sim at 9db4328), C = code read, D = repo docs only.
"""
import csv, re, subprocess, sys, pathlib
REPO = pathlib.Path(sys.argv[1]); OUT = pathlib.Path(sys.argv[2])
mvp = (REPO/"docs/MVP.md").read_text().splitlines()
def find(pattern, doc="docs/MVP.md"):
    lines = (REPO/doc).read_text().splitlines()
    for i, l in enumerate(lines, 1):
        if re.search(pattern, l): return f"{doc}:{i}", re.sub(r"^[-\d.\s\[\]|]*", "", l).strip()[:220]
    return doc, ""
# ---- profile membership ----------------------------------------------------
INI = REPO/"benchmarks/elecrow/platformio.ini"
def env_flags(env):
    out, on = [], False
    for l in INI.read_text().splitlines():
        if l.startswith("[env:"): on = l.strip() == f"[env:{env}]"
        elif on: out += re.findall(r"-D(PG_[A-Z0-9_]+)", l)
    return out
T = env_flags("elecrow_s3_genesis_trial")
B = ["PG_INFANT_CARE_PROBE","PG_SHELTER_CONDITION_PROBE","PG_BUILDING_UPKEEP_PROBE","PG_HOUSING_OCCUPANCY_PROBE","PG_STONE_TOOL_BENEFIT_PROBE","PG_REALISTIC_GESTATION_PROBE"]
sen = next(l for l in (REPO/"lab/Dockerfile").read_text().splitlines() if l.endswith("-o /usr/local/bin/lab-world-senescence"))
NB = [f if f != "PG_ANNUAL_SENESCENCE_PROBE" else "PG_NATURAL_BALANCE_LAB_PROBE" for f in re.findall(r"-D(PG_[A-Z0-9_]+)", sen)] + ["PG_WILDLIFE_CAUSE_EVIDENCE"]
def deps(header, flags):
    tu = pathlib.Path("/tmp/_mm.cpp"); tu.write_text(f'#include "{header}"\n')
    r = subprocess.run(["g++","-std=c++17","-MM",*[f"-D{f}" for f in flags],f"-I{REPO}",f"-I{REPO}/core",str(tu)],capture_output=True,text=True)
    return {pathlib.Path(p).name for p in r.stdout.replace("\\","").split() if p.endswith(".hpp")}
PROF = {"D": deps("storage/integrated_checkpoint.hpp", []), "B": deps("storage/integrated_checkpoint.hpp", B),
        "T": deps("core/integrated_world.hpp", T), "NB": deps("core/integrated_world.hpp", NB)}
def prof(h): 
    p = [k for k in ("D","B","T","NB") if h in PROF[k]]
    return "+".join(p) if p else "isolated"
tests_dir = REPO/"tests"
test_src = {p.stem: p.read_text() for p in tests_dir.glob("*_test.cpp")}
def tests_for(h):
    stem = h[:-4]; hits = set()
    ns = None
    src = (REPO/"core"/h) if (REPO/"core"/h).exists() else (REPO/"storage"/h)
    if src.exists():
        m = re.search(r"^namespace genesis::([a-z_]+)", src.read_text(), re.M); ns = m.group(1) if m else None
    for name, text in test_src.items():
        if name == f"{stem}_test" or re.search(rf'include.*[/"]{re.escape(h)}"', text) or (ns and re.search(rf"\b{ns}::", text)):
            hits.add(name)
    return sorted(hits)
# ---- curated rows -----------------------------------------------------------
# id: (family, source_regex or (doc,regex), implementing file:line + functions, headers for profile/tests,
#      authoritative fields, phase1 status, status, evidence, gap / exit criteria, plan step)
ROWS = []
def row(id, fam, src, impl, headers, fields, p1, status, ev, gap, step, p0=""):
    doc, rx = src if isinstance(src, tuple) else ("docs/MVP.md", src)
    where, text = find(rx, doc)
    hs = [h for h in headers]
    ROWS.append(dict(req_id=id, family=fam, source=where, requirement=text, implementing_files_functions=impl,
        runtime_profiles=";".join(f"{h}:{prof(h)}" for h in hs) or "n/a",
        authoritative_fields=fields, tests=";".join(sorted({t for h in hs for t in tests_for(h)}))[:600] or "none",
        phase1_status=p1, status=status, evidence=ev, gap_exit_criteria=gap, plan_step=step, p0_link=p0))
exec((pathlib.Path(__file__).parent/"matrix_rows.py").read_text())
cols = list(ROWS[0].keys())
with open(OUT, "w", newline="") as f:
    w = csv.DictWriter(f, fieldnames=cols); w.writeheader(); w.writerows(ROWS)
from collections import Counter
print(len(ROWS), "rows"); print(Counter(r["status"] for r in ROWS)); print(Counter(r["family"] for r in ROWS))
