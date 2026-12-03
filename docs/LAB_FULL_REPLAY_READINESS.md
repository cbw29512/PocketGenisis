# Full-engine state replay readiness

This is a disposable NucBox/host diagnostic, not a live Elecrow deployment or a statistical calibration result.

Compile from a qualified repository revision:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -Icore tools/lab_full_replay.cpp -o /tmp/lab-full-replay
bash lab/test_full_resume.sh /tmp/lab-full-replay
```

The smoke uses three seeds (1, 2, 3), 240 ticks each, and the existing diagnostic cadence of 60. For each seed it compares the entire final PGLF byte sequence from an uninterrupted run against separate processes stopped at tick 120 and resumed to tick 240. It also checks that backward targets, cadence changes, and accidental recreation are rejected without modifying the checkpoint.

The diagnostic saves at 600-tick boundaries and the requested endpoint. A hardware-capacity stop returns exit 3, a failure returns exit 1, completion returns 0. The output scope is disposable state replay; historical observer continuation is explicitly false. Use an empty dedicated directory for create, and the same directory, seed and cadence for resume. Never point it at a device or official world.

Release gates still open: complete mechanic integration, durable historical telemetry across restart and retirement, unique experiment identity/revision binding, geographic research communities, technology effects, statistical qualification and actual device tests. No claim that a 240-tick smoke qualifies 100-year or 10,000-year behavior.
