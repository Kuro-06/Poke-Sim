#include "DamageCalculator.hpp"
#include "TypeChart.hpp"
#include <random>
#include <algorithm>

int DamageCalculator::calculateDamage(const Pokemon& attacker, const Pokemon& defender, const Move& move, bool& isCritical, bool halveDefense) {
    if (move.getCategory() == Category::STATUS) return 0;

    int level = attacker.getLevel();
    int attackStat = (move.getCategory() == Category::PHYSICAL) ? attacker.getAttack() : attacker.getSpecialStat();
    int defenseStat = (move.getCategory() == Category::PHYSICAL) ? defender.getDefense() : defender.getSpecialStat();

    if (halveDefense) defenseStat = std::max(1, defenseStat / 2);

    std::random_device rd; std::mt19937 gen(rd());
    

    int critChance = (move.getSpecialEffect() == MoveEffect::HIGH_CRIT) ? 8 : 16;
    std::uniform_int_distribution<> critDist(1, critChance);
    isCritical = (critDist(gen) == 1);
    double critMultiplier = isCritical ? 2.0 : 1.0;

    double damage = (((2.0 * level * critMultiplier / 5.0) + 2.0) * move.getPower() * attackStat / defenseStat) / 50.0 + 2.0;

    double stab = 1.0;
    if (move.getType() == attacker.getType1() || move.getType() == attacker.getType2()) stab = 1.5;
    
    double effectiveness = TypeChart::getEffectiveness(move.getType(), defender.getType1()) * TypeChart::getEffectiveness(move.getType(), defender.getType2());
    
    std::uniform_int_distribution<> damageDist(85, 100);
    double randomModifier = damageDist(gen) / 100.0;

    return static_cast<int>(damage * stab * effectiveness * randomModifier);
}

int DamageCalculator::calculateConfusionDamage(const Pokemon& attacker) {
    int level = attacker.getLevel();
    int attackStat = attacker.getAttack();
    int defenseStat = attacker.getDefense();
    

    double damage = (((2.0 * level / 5.0) + 2.0) * 40 * attackStat / defenseStat) / 50.0 + 2.0;
    
    std::random_device rd; std::mt19937 gen(rd());
    std::uniform_int_distribution<> damageDist(85, 100);
    return static_cast<int>(damage * (damageDist(gen) / 100.0));
}