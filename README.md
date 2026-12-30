# PokeSim

A C++17 Generation 1 Pokemon 1v1 battle simulator with a CLI frontend, a headless simulation engine, GoogleTest unit/invariant tests, and a small benchmark suite.

## Overview

- `include/Database.hpp` & `include/TypeChart.hpp` store all 151 Gen 1 species (6,040 B), 163 moves (6,520 B), and the 16x16 Gen 1 type chart (256 B) in `constexpr` arrays checked with `static_assert`. Combat code indexes directly by `SpeciesId`/`MoveId`, while CLI name lookups use binary search over compile-time sorted `std::string_view` tables.
- `Pokemon` (70 B) and `BattleState` (184 B) use fixed-size arrays and move slot indices so the entire battle state is trivially copyable. Rollouts and multi-threaded batch runs just copy `BattleState` by value with no heap allocations or locks.
- `BattleEngine` is separate from terminal I/O. It takes an optional `EventSink` (`ConsoleEventSink` for CLI output, `VectorEventSink` for tests, or `nullptr` for silent runs) and uses an internal `xoshiro256**` RNG (`BattleRng`) so seeded replays produce the same results across compilers.
- Move execution is driven by `MoveEffect` metadata in `MoveSpec`. Battle policies inherit from `Agent`: `CliAgent`, `RandomAgent`, `GreedyDamageAgent`, and `MonteCarloSearchAgent` (fixed-horizon rollouts per legal move with shared per-rollout seeds).

## Build and Run

Requires CMake 3.16+ and a C++17 compiler. GoogleTest is fetched automatically if not installed.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Debug build with sanitizers:

```bash
# ASan + UBSan
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DPOKESIM_ENABLE_SANITIZERS=ON
cmake --build build-san --parallel
ctest --test-dir build-san --output-on-failure

# Or individually: -DPOKESIM_ENABLE_ASAN=ON / -DPOKESIM_ENABLE_UBSAN=ON
```

CLI examples:

```bash
# Interactive battle against the rollout search AI
./build/PokeSim --p1 Charizard --p2 Mewtwo --ai search --seed 42

# AI vs AI
./build/PokeSim --auto --p1 Alakazam --p2 Snorlax --ai search --seed 7

# List available species or moves
./build/PokeSim --list-species
./build/PokeSim --list-moves
```

Available `--ai` modes: `pvp`, `random`, `greedy`, `search`.

## Benchmarks

Run `./build/PokeSimBench` (or `--smoke` for a quick run). Numbers below are from an Apple M3 (Apple Clang 17.0.0, Release `-O3`):

| Benchmark | Result |
| :--- | :--- |
| Static `constexpr` tables | 12.8 KB total (`TypeChart` 256 B, 151 species 6,040 B, 163 moves 6,520 B) |
| State sizes | `Pokemon`: 70 B, `BattleState`: 184 B (peak RSS ~2.38 MB) |
| Species lookup + init (1M ops) | 4.13 ns/op (`SpeciesId` array) vs 26.93 ns/op (`unordered_map<string, Pokemon>`, 6.52x faster); 33.30 ns/op (`string_view` binary search) |
| Single-threaded sim (100k battles, 385,179 turns) | 770,254 battles/sec (2.97M turns/sec), latency p50 0.92 us / p95 2.75 us / p99 6.50 us |
| Multi-threaded scaling (400k battles, 8 cores) | 1T: 791.6k/s, 2T: 1.58M/s (2.00x), 4T: 3.11M/s (3.94x), 8T: 5.33M/s (6.73x), matching XOR digest across all thread counts |
| AI mirror matchups (1,000 games, 32 rollouts/move, horizon 10) | `MonteCarloSearchAgent`: 84.3% vs `RandomAgent` (808W/151L/41D), 56.7% vs `GreedyDamageAgent` (537W/410L/53D), decision latency p50 115.54 us / p95 243.62 us |

## Tests and CI

`tests/` contains 27 GoogleTest cases covering table/type-chart checks (including Gen 1 quirks and mono-type handling), stat stages, damage calculation, burn/paralysis/crits, multi-turn move mechanics (`Fly`, `Dig`, `Rest`, `Freeze`, `Disable`/`Struggle`, `Bide`, `Leech Seed`, `Mirror Move`, `Substitute`, `Hyper Beam`, `Counter`, `Dream Eater`, `Explosion`), value-copy safety mid-charge, CLI invalid-input/EOF handling, replay determinism, a 1,000-battle randomized invariant test, and AI win-rate checks.

`.github/workflows/ci.yml` builds and runs tests plus CLI/benchmark smoke checks on Ubuntu (GCC and Clang, Debug with ASan/UBSan and Release `-O3`) and macOS (Clang Release `-O3`).
