#pragma once

#include "Move.hpp"
#include "Pokemon.hpp"
#include "Rng.hpp"

namespace pokesim {

struct DamageResult {
    int damage = 0;
    float effectiveness = 1.0f;
    bool isCritical = false;
};

class DamageCalculator {
public:
    static DamageResult calculateDamage(const Pokemon& attacker,
                                        const Pokemon& defender,
                                        const MoveSpec& move,
                                        BattleRng& rng,
                                        bool halveDefense = false) noexcept;

    static int calculateConfusionDamage(const Pokemon& attacker, BattleRng& rng) noexcept;
    static int expectedDamage(const Pokemon& attacker,
                              const Pokemon& defender,
                              const MoveSpec& move) noexcept;
};

} 
