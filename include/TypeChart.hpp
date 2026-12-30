#pragma once

#include "Types.hpp"
#include <array>
#include <cstdint>

namespace pokesim {

namespace detail {

constexpr std::array<std::array<uint8_t, kTypeCount>, kTypeCount> buildTypeChartTable() noexcept {
    std::array<std::array<uint8_t, kTypeCount>, kTypeCount> t{};
    for (std::size_t a = 0; a < kTypeCount; ++a) {
        for (std::size_t d = 0; d < kTypeCount; ++d) {
            t[a][d] = 2; // 1.0x neutral default
        }
    }

    auto set = [&](Type atk, Type def, uint8_t code) {
        t[static_cast<std::size_t>(atk)][static_cast<std::size_t>(def)] = code;
    };

    // NORMAL
    set(Type::NORMAL, Type::ROCK, 1);
    set(Type::NORMAL, Type::GHOST, 0);

    // FIRE
    set(Type::FIRE, Type::BUG, 4);
    set(Type::FIRE, Type::GRASS, 4);
    set(Type::FIRE, Type::ICE, 4);
    set(Type::FIRE, Type::ROCK, 1);
    set(Type::FIRE, Type::FIRE, 1);
    set(Type::FIRE, Type::WATER, 1);
    set(Type::FIRE, Type::DRAGON, 1);

    // WATER
    set(Type::WATER, Type::GROUND, 4);
    set(Type::WATER, Type::ROCK, 4);
    set(Type::WATER, Type::FIRE, 4);
    set(Type::WATER, Type::WATER, 1);
    set(Type::WATER, Type::GRASS, 1);
    set(Type::WATER, Type::DRAGON, 1);

    // ELECTRIC
    set(Type::ELECTRIC, Type::FLYING, 4);
    set(Type::ELECTRIC, Type::WATER, 4);
    set(Type::ELECTRIC, Type::GROUND, 0);
    set(Type::ELECTRIC, Type::GRASS, 1);
    set(Type::ELECTRIC, Type::ELECTRIC, 1);
    set(Type::ELECTRIC, Type::DRAGON, 1);

    // GRASS
    set(Type::GRASS, Type::GROUND, 4);
    set(Type::GRASS, Type::ROCK, 4);
    set(Type::GRASS, Type::WATER, 4);
    set(Type::GRASS, Type::FLYING, 1);
    set(Type::GRASS, Type::POISON, 1);
    set(Type::GRASS, Type::BUG, 1);
    set(Type::GRASS, Type::FIRE, 1);
    set(Type::GRASS, Type::GRASS, 1);
    set(Type::GRASS, Type::DRAGON, 1);

    // ICE
    set(Type::ICE, Type::FLYING, 4);
    set(Type::ICE, Type::GROUND, 4);
    set(Type::ICE, Type::GRASS, 4);
    set(Type::ICE, Type::DRAGON, 4);
    set(Type::ICE, Type::WATER, 1);
    set(Type::ICE, Type::ICE, 1);

    // FIGHTING
    set(Type::FIGHTING, Type::NORMAL, 4);
    set(Type::FIGHTING, Type::ROCK, 4);
    set(Type::FIGHTING, Type::ICE, 4);
    set(Type::FIGHTING, Type::FLYING, 1);
    set(Type::FIGHTING, Type::POISON, 1);
    set(Type::FIGHTING, Type::BUG, 1);
    set(Type::FIGHTING, Type::PSYCHIC, 1);
    set(Type::FIGHTING, Type::GHOST, 0);

    // POISON (Gen 1: SE against Bug)
    set(Type::POISON, Type::GRASS, 4);
    set(Type::POISON, Type::BUG, 4);
    set(Type::POISON, Type::POISON, 1);
    set(Type::POISON, Type::GROUND, 1);
    set(Type::POISON, Type::ROCK, 1);
    set(Type::POISON, Type::GHOST, 1);

    // GROUND
    set(Type::GROUND, Type::POISON, 4);
    set(Type::GROUND, Type::ROCK, 4);
    set(Type::GROUND, Type::FIRE, 4);
    set(Type::GROUND, Type::ELECTRIC, 4);
    set(Type::GROUND, Type::FLYING, 0);
    set(Type::GROUND, Type::BUG, 1);
    set(Type::GROUND, Type::GRASS, 1);

    // FLYING
    set(Type::FLYING, Type::FIGHTING, 4);
    set(Type::FLYING, Type::BUG, 4);
    set(Type::FLYING, Type::GRASS, 4);
    set(Type::FLYING, Type::ROCK, 1);
    set(Type::FLYING, Type::ELECTRIC, 1);

    // PSYCHIC
    set(Type::PSYCHIC, Type::FIGHTING, 4);
    set(Type::PSYCHIC, Type::POISON, 4);
    set(Type::PSYCHIC, Type::PSYCHIC, 1);

    // BUG (Gen 1: SE against Poison)
    set(Type::BUG, Type::GRASS, 4);
    set(Type::BUG, Type::PSYCHIC, 4);
    set(Type::BUG, Type::POISON, 4);
    set(Type::BUG, Type::FIGHTING, 1);
    set(Type::BUG, Type::FLYING, 1);
    set(Type::BUG, Type::GHOST, 1);
    set(Type::BUG, Type::FIRE, 1);

    // ROCK
    set(Type::ROCK, Type::FLYING, 4);
    set(Type::ROCK, Type::BUG, 4);
    set(Type::ROCK, Type::FIRE, 4);
    set(Type::ROCK, Type::ICE, 4);
    set(Type::ROCK, Type::FIGHTING, 1);
    set(Type::ROCK, Type::GROUND, 1);

    // GHOST (Gen 1 bug: Psychic is immune to Ghost)
    set(Type::GHOST, Type::GHOST, 4);
    set(Type::GHOST, Type::NORMAL, 0);
    set(Type::GHOST, Type::PSYCHIC, 0);

    // DRAGON
    set(Type::DRAGON, Type::DRAGON, 4);

    return t;
}

} 

// Compile-time 16x16 type eff table (256 bytes).
class TypeChart {
public:
    static inline constexpr auto kTable = detail::buildTypeChartTable();

    static constexpr float getEffectiveness(Type attackType, Type defenseType) noexcept {
        if (attackType == Type::NONE || defenseType == Type::NONE) {
            return 1.0f;
        }
        const auto a = static_cast<std::size_t>(attackType);
        const auto d = static_cast<std::size_t>(defenseType);
        if (a >= kTypeCount || d >= kTypeCount) {
            return 1.0f;
        }
        return static_cast<float>(kTable[a][d]) * 0.5f;
    }

    static constexpr float getDualEffectiveness(Type attackType, Type def1, Type def2) noexcept {
        const float m1 = getEffectiveness(attackType, def1);
        if (def2 == Type::NONE || def2 == def1) {
            return m1;
        }
        return m1 * getEffectiveness(attackType, def2);
    }
};

static_assert(sizeof(TypeChart::kTable) == 256, "16x16 compact type chart must fit in 256 bytes");
static_assert(TypeChart::getEffectiveness(Type::GHOST, Type::PSYCHIC) == 0.0f, "Gen 1: Psychic immune to Ghost");
static_assert(TypeChart::getEffectiveness(Type::BUG, Type::POISON) == 2.0f, "Gen 1: Bug SE vs Poison");
static_assert(TypeChart::getEffectiveness(Type::POISON, Type::BUG) == 2.0f, "Gen 1: Poison SE vs Bug");
static_assert(TypeChart::getDualEffectiveness(Type::WATER, Type::FIRE, Type::NONE) == 2.0f, "Mono-type must not square");
static_assert(TypeChart::getDualEffectiveness(Type::WATER, Type::ROCK, Type::GROUND) == 4.0f, "Dual-type 4x weakness");

}