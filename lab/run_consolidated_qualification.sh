#!/usr/bin/env bash
set -euo pipefail
# Run only fresh, disposable experiments, never point this at a live world.
seed=${1:?seed required}
arm=${2:?arm A/B/C/D/E/F/G/H/I/J/K/L required}
out=${3:?fresh output directory required}
years=${4:-25}
[[ "$years" == 25 || "$years" == 100 ]] || { echo "supported qualification horizons: 25 or 100 years" >&2; exit 1; }
split=$((years*4/5))
through=$((years*43200))
[[ "$seed" =~ ^[123]$ ]] || { echo "invalid qualification seed" >&2; exit 1; }
[[ ! -e "$out" ]] || { echo "refusing existing output" >&2; exit 1; }
mkdir -p "$out"
trap 'echo "Qualification failed: seed=$seed arm=$arm line=$LINENO" >&2' ERR
flags=(-DPG_LAB_FOOD_MOISTURE_EXPERIMENT -DPG_LAB_CAREER_TIME_EXPERIMENT -DPG_LAB_WORD_KNOWLEDGE_EXPERIMENT -DPG_LAB_SPARSE_RESEARCH_EXPERIMENT)
case "$arm" in
    A) ;;
    B) flags+=(-DPG_LAB_FAMILY_WINDOW_EXPERIMENT) ;;
    C) flags+=(-DPG_LAB_FAMILY_WINDOW_EXPERIMENT -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT) ;;
    D) flags+=(-DPG_LAB_FAMILY_WINDOW_EXPERIMENT -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT
              -DPG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT -DPG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT) ;;
    E|F|G|H|I|J|K|L) flags+=(-DPG_LAB_GENESIS_ORIGIN_EXPERIMENT -DPG_LAB_FAMILY_WINDOW_EXPERIMENT
              -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT -DPG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
              -DPG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT) ;;
    *) echo "invalid arm" >&2; exit 1 ;;
esac
# Arm F changes only the annual event policy relative to Arm E.
if [[ "$arm" == F ]]; then
    flags+=(-DPG_LAB_SPECTRUM_EXPERIMENT)
fi
if [[ "$arm" == G || "$arm" == J || "$arm" == K || "$arm" == L ]]; then
    # Arm G changes only environmental disease admission relative to E.
    flags+=(-DPG_LAB_DISEASE_INTRODUCTION_EXPERIMENT)
fi
if [[ "$arm" == H || "$arm" == J ]]; then
    flags+=(-DPG_LAB_WILDLIFE_FATALITY_EXPERIMENT -DPG_LAB_PREDATOR_RUNTIME_EXPERIMENT)
fi
if [[ "$arm" == I || "$arm" == K || "$arm" == L ]]; then
    flags+=(-DPG_LAB_WILDLIFE_FATALITY_EXPERIMENT -DPG_LAB_SHARED_HAZARD_EXPERIMENT -DPG_LAB_WORK_ACCIDENT_EXPERIMENT)
fi
if [[ "$arm" == L ]]; then
    flags+=(-DPG_LAB_PREDATOR_RUNTIME_EXPERIMENT -DPG_LAB_COMBINED_HAZARD_EXPERIMENT)
fi
revision=$(git rev-parse HEAD)
printf '%s\n' "$revision" >"$out/source-revision.txt"
printf '%s\n' "${flags[@]}" >"$out/flags.txt"
g++ --version >"$out/compiler.txt"
binary=$(mktemp)
trap 'rm -f -- "$binary"' EXIT
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -fsanitize=undefined -fno-sanitize-recover=undefined -Icore \
    "-DPG_SOURCE_REV=\"$revision\"" "${flags[@]}" tools/lab_full_engine.cpp -o "$binary"
run(){
    "$binary" --seed "$seed" --cadence 43200 --output "$out/run" "$@" \
        >>"$out/status.jsonl" 2>>"$out/engine.log"
}
if [[ "$arm" =~ ^[D-L]$ ]]; then
    run --years "$split"
    run --resume --years "$years"
else
    run --years "$years"
fi
# A no-op reopen validates the committed manifest prefix and checkpoint.
run --resume --years "$years"
root="$out/run/seed-$seed"
if [[ "$arm" =~ ^[D-L]$ ]]; then
    python3 lab/audit_personality_prefix.py "$root" --through-tick "$through" >"$out/personality-audit.json"
fi
if [[ "$arm" =~ ^[E-L]$ ]]; then
    # Audit only after the engine has verified its completed checkpoint.
    python3 lab/audit_demographic_prefix.py "$root" --through-tick "$through" >"$out/demographic-audit.json"
fi
if [[ "$arm" == F ]]; then
    python3 lab/audit_spectrum_prefix.py "$root" "$through" >"$out/spectrum-audit.json"
fi
python3 lab/audit_career_positions.py "$root" --through-tick "$through" >"$out/career-position-audit.json"
python3 lab/audit_economic_work.py "$root" --through-tick "$through" >"$out/economic-work-audit.json"
python3 lab/audit_career_time.py "$root" --through-tick "$through" >"$out/career-time-audit.json"
python3 lab/summarize_qualification.py "$root" "$arm" "$out" "$years" >"$out/summary.json"
cat "$out/summary.json"
