#!/usr/bin/env bash
set -Eeuo pipefail
umask 077
# Deliberately separate from legacy A-L comparison. No default conflict
# coefficients: the owner must supply an approved statistical configuration.
seed=${1:?requested seed 1-3 required}
out=${2:?fresh output directory required}
years=${3:?25 or 100 years required}
: "${PG_CONFLICT_GATE_FACES:?approved D1000 gate required}"
: "${PG_CONFLICT_ESCALATION_FACES:?approved D1000 escalation required}"
: "${PG_CONFLICT_MAX_DAMAGE:?approved damage bound required}"
[[ "$seed" =~ ^[123]$ && "$years" =~ ^(25|100)$ ]] || exit 2
for value in "$PG_CONFLICT_GATE_FACES" "$PG_CONFLICT_ESCALATION_FACES" "$PG_CONFLICT_MAX_DAMAGE"; do
    [[ "$value" =~ ^[1-9][0-9]{0,2}$ ]] || exit 2
done
(( PG_CONFLICT_MAX_DAMAGE <= 100 )) || exit 2
[[ ! -e "$out" ]] || { echo "refusing existing output" >&2; exit 2; }
[[ -z "$(git status --porcelain --untracked-files=no)" ]] || { echo "dirty tracked source" >&2; exit 2; }
rev=$(git rev-parse HEAD)
mkdir -p "$out"
trap 'echo "Unified qualification failed at line $LINENO; preserve evidence at $out" >&2' ERR
bin=$(mktemp)
trap 'rm -f -- "$bin"' EXIT
flags=(-DPG_LAB_MVP_WIRING_EXPERIMENT
       "-DPG_CONFLICT_GATE_FACES=$PG_CONFLICT_GATE_FACES"
       "-DPG_CONFLICT_ESCALATION_FACES=$PG_CONFLICT_ESCALATION_FACES"
       "-DPG_CONFLICT_MAX_DAMAGE=$PG_CONFLICT_MAX_DAMAGE")
printf '%s\n' "$rev" >"$out/source-revision.txt"
printf '%s\n' "${flags[@]}" >"$out/flags.txt"
g++ --version >"$out/compiler.txt"
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -fsanitize=undefined -fno-sanitize-recover=undefined -Icore \
    "-DPG_SOURCE_REV=\"$rev\"" "${flags[@]}" tools/lab_full_engine.cpp -o "$bin"
run(){
    "$bin" --seed "$seed" --cadence 43200 --output "$out/run" "$@" \
        >>"$out/status.jsonl" 2>>"$out/engine.log"
}
run --years "$((years*4/5))"
run --resume --years "$years"
run --resume --years "$years"
python3 lab/audit_unified_qualification.py "$out/run/seed-$seed" "$((years*43200))" "$rev" >"$out/unified-audit.json"
cat "$out/unified-audit.json"
