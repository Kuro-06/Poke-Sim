#pragma once
#include "Pokemon.hpp"
#include "Move.hpp"

class DamageCalculator {
public:
    static int calculateDamage(const Pokemon& attacker, const Pokemon& defender, const Move& move, bool& isCritical, bool halveDefense = false);
    
    static int calculateConfusionDamage(const Pokemon& attacker);
};