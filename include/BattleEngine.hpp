#pragma once

#include "BattleEvents.hpp"
#include "Pokemon.hpp"
#include "Rng.hpp"
#include <cstdint>
#include <type_traits>

namespace pokesim {

class Agent;

inline constexpr uint8_t kStruggleSlot = 0xFF;
inline constexpr uint8_t kFreeChoiceSlot = 0xFE;

struct BattleState {
    Pokemon p1{};
    Pokemon p2{};
    BattleRng rng{};
    uint32_t turn = 0;

    BattleState() noexcept = default;
    BattleState(const Pokemon& first, const Pokemon& second, uint64_t seed = 42) noexcept
        : p1(first), p2(second), rng(seed), turn(0) {}

    bool isOver() const noexcept { return p1.isFainted() || p2.isFainted(); }

    // 0 = P1 wins, 1 = P2 wins, -1 = ongoing or double-KO draw
    int8_t winner() const noexcept {
        if (p1.isFainted() && p2.isFainted()) return -1;
        if (p2.isFainted()) return 0;
        if (p1.isFainted()) return 1;
        return -1;
    }

    uint64_t stateHash() const noexcept;
};

static_assert(std::is_trivially_copyable_v<BattleState>, "BattleState must be trivially copyable");
static_assert(sizeof(BattleState) <= 256, "BattleState must stay compact (<= 256 bytes)");

struct BattleResult {
    int8_t winner = -1; // 0 = P1, 1 = P2, -1 = draw / turn limit
    uint32_t turns = 0;
    uint64_t finalHash = 0;
};

class BattleEngine {
public:

    static uint8_t forcedMoveSlot(const Pokemon& combatant) noexcept;

    static uint8_t resolveMoveSlot(const Pokemon& combatant, uint8_t requestedSlot) noexcept;

    static void stepTurn(BattleState& state,
                         uint8_t p1RequestedSlot,
                         uint8_t p2RequestedSlot,
                         EventSink* sink = nullptr) noexcept;

    static BattleResult runBattle(BattleState& state,
                                  Agent& p1Agent,
                                  Agent& p2Agent,
                                  EventSink* sink = nullptr,
                                  uint32_t maxTurns = 500);

private:
    static void executeAction(BattleState& state,
                              uint8_t actorSide,
                              uint8_t slot,
                              EventSink* sink) noexcept;

    static void executeMoveSpec(BattleState& state,
                                uint8_t actorSide,
                                uint8_t slot,
                                const MoveSpec& spec,
                                int recursionDepth,
                                EventSink* sink) noexcept;

    static void executeStatusMove(BattleState& state,
                                  uint8_t actorSide,
                                  uint8_t slot,
                                  const MoveSpec& spec,
                                  int recursionDepth,
                                  EventSink* sink) noexcept;

    static void applyEndOfTurn(BattleState& state,
                               uint8_t side,
                               EventSink* sink) noexcept;
};

} 
