#include "Agent.hpp"
#include "BattleEngine.hpp"
#include "Database.hpp"
#include "Rng.hpp"
#include "TypeChart.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

#if defined(__APPLE__) || defined(__linux__)
#include <sys/resource.h>
#endif

namespace {

using namespace pokesim;
using Clock = std::chrono::steady_clock;

template <typename T>
inline void doNotOptimize(const T& value) {
    asm volatile("" : : "r,m"(value) : "memory");
}

double getPeakRssMB() {
#if defined(__APPLE__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<double>(usage.ru_maxrss) / (1024.0 * 1024.0);
    }
#elif defined(__linux__)
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) == 0) {
        return static_cast<double>(usage.ru_maxrss) / 1024.0;
    }
#endif
    return 0.0;
}

double percentile(std::vector<double>& sortedVals, double p) {
    if (sortedVals.empty()) return 0.0;
    const std::size_t idx =
        std::min<std::size_t>(sortedVals.size() - 1,
                              static_cast<std::size_t>(p * static_cast<double>(sortedVals.size() - 1)));
    return sortedVals[idx];
}

struct LegacyMove {
    std::string name;
    Type type;
    Category category;
    int power, accuracy, maxPP, currentPP, priority;
    StatusCondition effect;
    int effectChance;
    MoveEffect specialEffect;
};

struct LegacyPokemon {
    std::string name;
    Type type1, type2;
    int level, maxHP, currentHP, attack, defense, specialStat, speed;
    StatusCondition status = StatusCondition::NONE;
    std::unordered_map<StatStage, int> statStages;
    std::vector<LegacyMove> knownMoves;
};

const std::unordered_map<std::string, LegacyPokemon>& buildLegacyPokedex() {
    static const std::unordered_map<std::string, LegacyPokemon> map = [] {
        std::unordered_map<std::string, LegacyPokemon> m;
        for (const auto& s : kSpeciesTable) {
            LegacyPokemon lp{};
            lp.name = std::string(s.name);
            lp.type1 = s.type1;
            lp.type2 = s.type2;
            lp.level = 50;
            lp.maxHP = s.baseHP + 60;
            lp.currentHP = lp.maxHP;
            lp.attack = s.baseAttack + 5;
            lp.defense = s.baseDefense + 5;
            lp.specialStat = s.baseSpecial + 5;
            lp.speed = s.baseSpeed + 5;
            m.emplace(lp.name, std::move(lp));
        }
        return m;
    }();
    return map;
}

Pokemon makeProceduralCombatant(BattleRng& rng) noexcept {
    const auto sp = static_cast<SpeciesId>(rng.nextInt(0, static_cast<int>(kSpeciesCount) - 1));
    Pokemon p(sp, 50);

    for (int i = 0; i < 4; ++i) {
        const auto m = static_cast<MoveId>(rng.nextInt(0, static_cast<int>(kMoveCount) - 2));
        p.addMove(m);
    }
    return p;
}

BattleState makeBattleForIndex(uint64_t battleIdx, uint64_t baseSeed) noexcept {
    BattleRng setupRng(baseSeed ^ (battleIdx * 0x9E3779B97F4A7C15ULL));
    Pokemon p1 = makeProceduralCombatant(setupRng);
    Pokemon p2 = makeProceduralCombatant(setupRng);
    return BattleState(p1, p2, setupRng.nextU64());
}

void runLayoutReport() {
    std::cout << "=== 1. Memory & Static Table Layout ===\n";
    std::cout << "  sizeof(SpeciesSpec)      : " << sizeof(SpeciesSpec) << " bytes\n";
    std::cout << "  sizeof(MoveSpec)         : " << sizeof(MoveSpec) << " bytes\n";
    std::cout << "  sizeof(Move)             : " << sizeof(Move) << " bytes\n";
    std::cout << "  sizeof(BattleRng)        : " << sizeof(BattleRng) << " bytes\n";
    std::cout << "  sizeof(Pokemon)          : " << sizeof(Pokemon) << " bytes (trivially copyable)\n";
    std::cout << "  sizeof(BattleState)      : " << sizeof(BattleState) << " bytes (trivially copyable)\n";
    std::cout << "  sizeof(TypeChart::kTable): " << sizeof(TypeChart::kTable) << " bytes\n";
    std::cout << "  sizeof(kSpeciesTable)    : " << sizeof(kSpeciesTable) << " bytes (151 entries, constexpr)\n";
    std::cout << "  sizeof(kMoveTable)       : " << sizeof(kMoveTable) << " bytes (163 entries, constexpr)\n\n";
}

void runLookupComparison(int iterations) {
    std::cout << "=== 2. Species Lookup + Instantiation A/B (" << iterations << " ops) ===\n";
    const auto& legacyMap = buildLegacyPokedex();

    std::vector<std::string> queryStrings;
    std::vector<std::string_view> queryViews;
    std::vector<SpeciesId> queryIds;
    queryStrings.reserve(kSpeciesCount);
    queryViews.reserve(kSpeciesCount);
    queryIds.reserve(kSpeciesCount);
    for (const auto& s : kSpeciesTable) {
        queryStrings.emplace_back(s.name);
        queryViews.push_back(s.name);
        queryIds.push_back(s.id);
    }

    uint64_t sinkLegacy = 0;
    const auto t0 = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        const auto& key = queryStrings[static_cast<std::size_t>(i) % kSpeciesCount];
        LegacyPokemon copy = legacyMap.at(key);
        sinkLegacy += static_cast<uint64_t>(copy.maxHP);
    }
    const auto t1 = Clock::now();
    doNotOptimize(sinkLegacy);

    uint64_t sinkSv = 0;
    const auto t2 = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        const auto key = queryViews[static_cast<std::size_t>(i) % kSpeciesCount];
        const auto id = findSpeciesByName(key);
        Pokemon p = Pokedex::getSpecies(*id);
        sinkSv += static_cast<uint64_t>(p.maxHP());
    }
    const auto t3 = Clock::now();
    doNotOptimize(sinkSv);

    uint64_t sinkEnum = 0;
    const auto t4 = Clock::now();
    for (int i = 0; i < iterations; ++i) {
        const SpeciesId id = queryIds[static_cast<std::size_t>(i) % kSpeciesCount];
        Pokemon p = Pokedex::getSpecies(id);
        sinkEnum += static_cast<uint64_t>(p.maxHP());
    }
    const auto t5 = Clock::now();
    doNotOptimize(sinkEnum);

    const double legacyNs =
        std::chrono::duration<double, std::nano>(t1 - t0).count() / static_cast<double>(iterations);
    const double svNs =
        std::chrono::duration<double, std::nano>(t3 - t2).count() / static_cast<double>(iterations);
    const double enumNs =
        std::chrono::duration<double, std::nano>(t5 - t4).count() / static_cast<double>(iterations);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Legacy unordered_map<string, Pokemon> : " << legacyNs << " ns/op\n";
    std::cout << "  New constexpr string_view bsearch     : " << svNs << " ns/op ("
              << (legacyNs / svNs) << "x faster)\n";
    std::cout << "  New constexpr SpeciesId O(1) array    : " << enumNs << " ns/op ("
              << (legacyNs / enumNs) << "x faster)\n\n";
}

void runSingleThreadSimBenchmark(uint64_t numBattles) {
    std::cout << "=== 3. Single-Threaded Headless Battle Throughput (N=" << numBattles << ") ===\n";
    GreedyDamageAgent greedy1;
    GreedyDamageAgent greedy2;

    std::vector<double> battleUs;
    battleUs.reserve(static_cast<std::size_t>(numBattles));

    uint64_t totalTurns = 0;
    uint64_t xorHash = 0;
    uint64_t p1Wins = 0, p2Wins = 0, draws = 0;

    const auto wallStart = Clock::now();
    for (uint64_t i = 0; i < numBattles; ++i) {
        BattleState st = makeBattleForIndex(i, 0xC0FFEE1234ULL);
        const auto bt0 = Clock::now();
        const BattleResult res = BattleEngine::runBattle(st, greedy1, greedy2, nullptr, 200);
        const auto bt1 = Clock::now();
        battleUs.push_back(std::chrono::duration<double, std::micro>(bt1 - bt0).count());
        totalTurns += res.turns;
        xorHash ^= res.finalHash;
        if (res.winner == 0) ++p1Wins;
        else if (res.winner == 1) ++p2Wins;
        else ++draws;
    }
    const auto wallEnd = Clock::now();
    const double wallSec = std::chrono::duration<double>(wallEnd - wallStart).count();

    std::sort(battleUs.begin(), battleUs.end());

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "  Wall time       : " << (wallSec * 1000.0) << " ms\n";
    std::cout << "  Total turns     : " << totalTurns
              << " (avg " << (static_cast<double>(totalTurns) / static_cast<double>(numBattles))
              << " turns/battle)\n";
    std::cout << "  Throughput      : " << static_cast<uint64_t>(numBattles / wallSec)
              << " battles/sec | " << static_cast<uint64_t>(totalTurns / wallSec) << " turns/sec\n";
    std::cout << "  Battle latency  : p50=" << percentile(battleUs, 0.50)
              << " us | p95=" << percentile(battleUs, 0.95)
              << " us | p99=" << percentile(battleUs, 0.99) << " us\n";
    std::cout << "  Outcomes        : P1=" << p1Wins << " P2=" << p2Wins << " Draw=" << draws << "\n";
    std::cout << "  Digest (XOR)    : 0x" << std::hex << xorHash << std::dec << "\n\n";
}

void runMultiThreadScalingBenchmark(uint64_t numBattles) {
    const unsigned hwThreads = std::max(1U, std::thread::hardware_concurrency());
    std::vector<unsigned> threadCounts = {1};
    if (hwThreads >= 2) threadCounts.push_back(2);
    if (hwThreads >= 4) threadCounts.push_back(4);
    if (hwThreads > 4) threadCounts.push_back(hwThreads);

    std::cout << "=== 4. Multi-Threaded Lock-Free Rollout Scaling (N=" << numBattles
              << ", HW cores=" << hwThreads << ") ===\n";

    double baseBattlesPerSec = 0.0;
    uint64_t referenceDigest = 0;

    for (unsigned numThreads : threadCounts) {
        std::vector<uint64_t> partialHashes(numThreads, 0);
        std::vector<uint64_t> partialTurns(numThreads, 0);
        std::vector<std::thread> workers;
        workers.reserve(numThreads);

        const auto t0 = Clock::now();
        for (unsigned tid = 0; tid < numThreads; ++tid) {
            const uint64_t startIdx = (numBattles * tid) / numThreads;
            const uint64_t endIdx = (numBattles * (tid + 1)) / numThreads;
            workers.emplace_back([&, tid, startIdx, endIdx]() {
                GreedyDamageAgent a1;
                GreedyDamageAgent a2;
                uint64_t localXor = 0;
                uint64_t localTurns = 0;
                for (uint64_t i = startIdx; i < endIdx; ++i) {
                    BattleState st = makeBattleForIndex(i, 0xBEEF5678ULL);
                    const BattleResult res = BattleEngine::runBattle(st, a1, a2, nullptr, 200);
                    localXor ^= res.finalHash;
                    localTurns += res.turns;
                }
                partialHashes[tid] = localXor;
                partialTurns[tid] = localTurns;
            });
        }
        for (auto& w : workers) w.join();
        const auto t1 = Clock::now();

        uint64_t combinedXor = 0;
        uint64_t combinedTurns = 0;
        for (unsigned tid = 0; tid < numThreads; ++tid) {
            combinedXor ^= partialHashes[tid];
            combinedTurns += partialTurns[tid];
        }

        const double sec = std::chrono::duration<double>(t1 - t0).count();
        const double bps = static_cast<double>(numBattles) / sec;
        const double tps = static_cast<double>(combinedTurns) / sec;
        if (numThreads == 1) {
            baseBattlesPerSec = bps;
            referenceDigest = combinedXor;
        }
        const bool digestMatch = (combinedXor == referenceDigest);

        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  " << std::setw(2) << numThreads << " thread(s): "
                  << std::setw(10) << static_cast<uint64_t>(bps) << " battles/sec | "
                  << std::setw(11) << static_cast<uint64_t>(tps) << " turns/sec | "
                  << (bps / baseBattlesPerSec) << "x speedup | digest="
                  << (digestMatch ? "MATCH" : "MISMATCH") << "\n";
    }
    std::cout << "\n";
}

void runAiPolicyBenchmark(uint64_t numMatchups) {
    std::cout << "=== 5. AI Policy Strength (Symmetric Mirror Matchups, N=" << numMatchups
              << ") & Search Latency ===\n";

    uint64_t greedyW = 0, greedyL = 0, greedyD = 0;
    uint64_t searchRandW = 0, searchRandL = 0, searchRandD = 0;
    uint64_t searchGreedyW = 0, searchGreedyL = 0, searchGreedyD = 0;
    std::vector<double> decisionUs;
    decisionUs.reserve(static_cast<std::size_t>(numMatchups) * 6);

    auto tally = [](int8_t w, uint64_t& wins, uint64_t& losses, uint64_t& draws) {
        if (w == 0) ++wins;
        else if (w == 1) ++losses;
        else ++draws;
    };

    for (uint64_t i = 0; i < numMatchups; ++i) {
        BattleRng setupRng(0xAAAA1111ULL ^ (i * 0x9E3779B97F4A7C15ULL));
        const Pokemon unit = makeProceduralCombatant(setupRng);
        const uint64_t seed = setupRng.nextU64();

        {
            BattleState st(unit, unit, seed);
            GreedyDamageAgent greedy;
            RandomAgent randAgent(1000 + i);
            tally(BattleEngine::runBattle(st, greedy, randAgent, nullptr, 200).winner,
                  greedyW, greedyL, greedyD);
        }
        {
            BattleState st(unit, unit, seed);
            MonteCarloSearchAgent search1(32, 10, 5000 + i);
            RandomAgent randAgent(6000 + i);
            tally(BattleEngine::runBattle(st, search1, randAgent, nullptr, 200).winner,
                  searchRandW, searchRandL, searchRandD);
        }
        {
            BattleState st2(unit, unit, seed);
            MonteCarloSearchAgent search2(32, 10, 7000 + i);
            GreedyDamageAgent greedyOpp;
            while (!st2.isOver() && st2.turn < 200) {
                const uint8_t f1 = BattleEngine::forcedMoveSlot(st2.p1);
                uint8_t s1 = f1;
                if (f1 == kFreeChoiceSlot) {
                    const auto dt0 = Clock::now();
                    s1 = search2.chooseMove(st2, 0);
                    const auto dt1 = Clock::now();
                    decisionUs.push_back(std::chrono::duration<double, std::micro>(dt1 - dt0).count());
                }
                const uint8_t f2 = BattleEngine::forcedMoveSlot(st2.p2);
                const uint8_t s2 = (f2 == kFreeChoiceSlot) ? greedyOpp.chooseMove(st2, 1) : f2;
                BattleEngine::stepTurn(st2, s1, s2, nullptr);
            }
            tally(st2.winner(), searchGreedyW, searchGreedyL, searchGreedyD);
        }
    }

    std::sort(decisionUs.begin(), decisionUs.end());

    auto printRow = [&](std::string_view label, uint64_t w, uint64_t l, uint64_t d) {
        const double decided = static_cast<double>(w + l);
        const double winPct = (decided > 0.0) ? (100.0 * static_cast<double>(w) / decided) : 0.0;
        std::cout << "  " << std::left << std::setw(29) << label << std::right << ": "
                  << std::fixed << std::setprecision(1) << winPct
                  << "% of decided (" << w << "W / " << l << "L / " << d << "D)\n";
    };

    printRow("GreedyDamage vs Random", greedyW, greedyL, greedyD);
    printRow("MonteCarloSearch vs Random", searchRandW, searchRandL, searchRandD);
    printRow("MonteCarloSearch vs Greedy", searchGreedyW, searchGreedyL, searchGreedyD);
    std::cout << std::setprecision(2);
    std::cout << "  Search turn decision latency : p50=" << percentile(decisionUs, 0.50)
              << " us | p95=" << percentile(decisionUs, 0.95)
              << " us | p99=" << percentile(decisionUs, 0.99)
              << " us (" << decisionUs.size() << " decisions)\n";
    std::cout << "  Peak RSS                     : " << getPeakRssMB() << " MB\n";
}

}

int main(int argc, char* argv[]) {
    bool smoke = false;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--smoke") {
            smoke = true;
        }
    }

    std::cout << "PokeSim v2 Benchmark Suite" << (smoke ? " (--smoke)" : "") << "\n\n";
    runLayoutReport();
    runLookupComparison(smoke ? 50000 : 1000000);
    runSingleThreadSimBenchmark(smoke ? 2000 : 100000);
    runMultiThreadScalingBenchmark(smoke ? 4000 : 400000);
    runAiPolicyBenchmark(smoke ? 50 : 1000);
    return 0;
}
