#include "Agent.hpp"
#include "BattleEngine.hpp"
#include "BattleEvents.hpp"
#include "Database.hpp"
#include "Rng.hpp"
#include <gtest/gtest.h>

using namespace pokesim;

namespace {

Pokemon makeRandomCombatant(BattleRng& rng) {
    const auto sp = static_cast<SpeciesId>(rng.nextInt(0, static_cast<int>(kSpeciesCount) - 1));
    Pokemon p(sp, 50);
    for (int i = 0; i < 4; ++i) {
        const auto m = static_cast<MoveId>(rng.nextInt(0, static_cast<int>(kMoveCount) - 2));
        p.addMove(m);
    }
    return p;
}

void assertPokemonInvariants(const Pokemon& p) {
    EXPECT_GE(p.currentHP(), 0);
    EXPECT_LE(p.currentHP(), p.maxHP());
    EXPECT_LE(p.moveCount(), Pokemon::kMaxMoves);
    for (uint8_t i = 0; i < p.moveCount(); ++i) {
        EXPECT_LE(p.moveAt(i).currentPP(), p.moveAt(i).maxPP());
    }
    for (std::size_t s = 0; s < kStatStageCount; ++s) {
        const int8_t st = p.statStage(static_cast<StatStage>(s));
        EXPECT_GE(st, Pokemon::kMinStatStage);
        EXPECT_LE(st, Pokemon::kMaxStatStage);
    }
    if (p.lockedMoveSlot() >= 0) {
        EXPECT_LT(static_cast<uint8_t>(p.lockedMoveSlot()), p.moveCount());
    }
    if (p.disabledMoveSlot() >= 0) {
        EXPECT_LT(static_cast<uint8_t>(p.disabledMoveSlot()), p.moveCount());
    }
}

} // namespace

TEST(DeterminismAndInvariants, IdenticalSeedsProduceBitIdenticalReplays) {
    BattleRng setup(2026);
    const Pokemon p1 = makeRandomCombatant(setup);
    const Pokemon p2 = makeRandomCombatant(setup);

    BattleState st1(p1, p2, 0xDEADBEEFULL);
    BattleState st2(p1, p2, 0xDEADBEEFULL);

    GreedyDamageAgent a1, a2;
    GreedyDamageAgent b1, b2;
    VectorEventSink sink1, sink2;

    const BattleResult r1 = BattleEngine::runBattle(st1, a1, a2, &sink1, 200);
    const BattleResult r2 = BattleEngine::runBattle(st2, b1, b2, &sink2, 200);

    EXPECT_EQ(r1.winner, r2.winner);
    EXPECT_EQ(r1.turns, r2.turns);
    EXPECT_EQ(r1.finalHash, r2.finalHash);
    ASSERT_EQ(sink1.events().size(), sink2.events().size());

    for (std::size_t i = 0; i < sink1.events().size(); ++i) {
        EXPECT_EQ(sink1.events()[i].type, sink2.events()[i].type);
        EXPECT_EQ(sink1.events()[i].value, sink2.events()[i].value);
        EXPECT_EQ(sink1.events()[i].remainingHP, sink2.events()[i].remainingHP);
    }
}

TEST(DeterminismAndInvariants, Fuzz1000BattlesAcrossAllSpeciesAndMovesPreserveInvariants) {
    BattleRng setup(0x13579BDFULL);
    for (int b = 0; b < 1000; ++b) {
        BattleState st(makeRandomCombatant(setup), makeRandomCombatant(setup), setup.nextU64());
        RandomAgent r1(setup.nextU64());
        RandomAgent r2(setup.nextU64());

        while (!st.isOver() && st.turn < 150) {
            const uint8_t f1 = BattleEngine::forcedMoveSlot(st.p1);
            const uint8_t f2 = BattleEngine::forcedMoveSlot(st.p2);
            const uint8_t s1 = (f1 == kFreeChoiceSlot) ? r1.chooseMove(st, 0) : f1;
            const uint8_t s2 = (f2 == kFreeChoiceSlot) ? r2.chooseMove(st, 1) : f2;
            BattleEngine::stepTurn(st, s1, s2, nullptr);
            assertPokemonInvariants(st.p1);
            assertPokemonInvariants(st.p2);
        }
    }
}

TEST(DeterminismAndInvariants, GreedyAndMonteCarloSearchDecisivelyBeatRandomAgent) {
    // Use symmetric mirror matchups (same random species + 4 moves on both sides) so policy
    // win-rate measures decision quality rather than random species mismatch (e.g. Magikarp vs Mewtwo).
    constexpr int kMatches = 200;
    BattleRng setup(77777);
    int greedyWins = 0;
    int searchWins = 0;

    for (int i = 0; i < kMatches; ++i) {
        const Pokemon combatant = makeRandomCombatant(setup);
        const uint64_t seed = setup.nextU64();

        {
            BattleState st(combatant, combatant, seed);
            GreedyDamageAgent greedy;
            RandomAgent rnd(seed ^ 1U);
            if (BattleEngine::runBattle(st, greedy, rnd, nullptr, 150).winner == 0) {
                ++greedyWins;
            }
        }
        {
            BattleState st(combatant, combatant, seed);
            MonteCarloSearchAgent search(12, 6, seed ^ 2U);
            RandomAgent rnd(seed ^ 1U);
            if (BattleEngine::runBattle(st, search, rnd, nullptr, 150).winner == 0) {
                ++searchWins;
            }
        }
    }

    EXPECT_GT(greedyWins, static_cast<int>(kMatches * 0.75))
        << "Greedy wins: " << greedyWins << "/" << kMatches;
    EXPECT_GT(searchWins, static_cast<int>(kMatches * 0.80))
        << "Search wins: " << searchWins << "/" << kMatches;
}
