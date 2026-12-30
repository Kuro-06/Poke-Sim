#pragma once

#include "Types.hpp"
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace pokesim {

// Immutable compile-time move definition
struct MoveSpec {
    MoveId id = MoveId::Tackle;
    std::string_view name{};
    Type type = Type::NORMAL;
    Category category = Category::PHYSICAL;
    uint16_t power = 0;
    uint8_t accuracy = 100; // 0 = auto-hit
    uint8_t maxPP = 0;
    int8_t priority = 0;
    StatusCondition statusEffect = StatusCondition::NONE;
    uint8_t effectChance = 0;
    MoveEffect specialEffect = MoveEffect::NONE;
    StatStage statTarget = StatStage::ATTACK;
    int8_t statDelta = 0;
    uint16_t effectParam = 0; // Fixed damage amount or effect flag
};

static_assert(std::is_trivially_copyable_v<MoveSpec>, "MoveSpec must be trivially copyable");

const MoveSpec& getMoveSpec(MoveId id) noexcept;
class Move {
public:
    constexpr Move() noexcept = default;
    explicit Move(MoveId id) noexcept;
    constexpr Move(MoveId id, uint8_t pp) noexcept : id_(id), currentPP_(pp) {}

    bool usePP() noexcept;
    void restorePP() noexcept;

    constexpr MoveId id() const noexcept { return id_; }
    constexpr uint8_t currentPP() const noexcept { return currentPP_; }

    const MoveSpec& spec() const noexcept { return getMoveSpec(id_); }

    std::string_view name() const noexcept { return spec().name; }
    Type type() const noexcept { return spec().type; }
    Category category() const noexcept { return spec().category; }
    int power() const noexcept { return spec().power; }
    int accuracy() const noexcept { return spec().accuracy; }
    int maxPP() const noexcept { return spec().maxPP; }
    int pp() const noexcept { return currentPP_; }
    int priority() const noexcept { return spec().priority; }
    StatusCondition statusEffect() const noexcept { return spec().statusEffect; }
    int effectChance() const noexcept { return spec().effectChance; }
    MoveEffect specialEffect() const noexcept { return spec().specialEffect; }

private:
    MoveId id_ = MoveId::Tackle;
    uint8_t currentPP_ = 0;
};

static_assert(std::is_trivially_copyable_v<Move>, "Move slot must be trivially copyable");
static_assert(sizeof(Move) <= 4, "Move slot must fit in 4 bytes");

}
