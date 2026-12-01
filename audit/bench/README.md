# Host benchmarks and size probes (outside the repo)

Set `R=/path/to/PocketGenisis` (checked out at 9db4328) before running these.

```bash
INC="-I$R -I$R/core -I$R/storage"
# Tick cost by living band + checkpoint encode cost (default/device profile)
g++ -std=c++17 -O2 $INC bench_tick.cpp -o bench_device && ./bench_device 1 45 60   > ../evidence/bench_device_seed1_45y.txt
# Same at 4,096 capacity (scale probe; RAM/codec-compatible)
g++ -std=c++17 -O2 $INC -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE bench_tick.cpp -o bench_4096 && ./bench_4096 3 120 60 > ../evidence/bench_4096_seed3_120y.txt
# Struct sizes
g++ -std=c++17 -O1 $INC sizes.cpp -o sizes_d && ./sizes_d          # default: State 320,896 B
g++ -std=c++17 -O1 $INC -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE sizes.cpp -o s4096 && ./s4096   # State 1,411,640 B
# sizes_t.cpp: build with the genesis-trial flag set (see evidence/profile_membership.txt, profile T); no codec include because T is not persistable (P0-6)
```
The results are host x86-64 timings. Device timings are estimated at 30–80× and remain unverified (elecrow_budgets.md §3).
