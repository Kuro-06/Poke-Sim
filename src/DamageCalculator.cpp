#include "DamageCalculator.hpp"
#include "TypeChart.hpp"
#include <algorithm>

namespace pokesim {

namespace {

int critDenominator(const Pokemon& attacker, const MoveSpec& move) noexcept {
    int denom = (move.specialEffect == MoveEffect::HIGH_CRIT) ? 4 : 16;
    if (attacker.statStage(StatStage::CRIT_RATE) > 0) {
        denom = std::max(2, denom / 2);
    }
    return denom;
}

}

DamageResult DamageCalculator::calculateDamage(const Pokemon& attacker,
                                               const Pokemon& defender,
                                               const MoveSpec& move,
                                               BattleRng& rng,
                                               bool halveDefense) noexcept {
    DamageResult res{};
    if (move.category == Category::STATUS || move.power == 0) {
        return res;
    }

    res.effectiveness = TypeChart::getDualEffectiveness(move.type, defender.type1(), defender.type2());
    if (res.effectiveness == 0.0f) {
        return res;
    }

    const int denom = critDenominator(attacker, move);
    res.isCritical = (rng.nextInt(1, denom) == 1);

    const bool ignoreStages = res.isCritical;
    const int level = attacker.level();
    const int attackStat = (move.category == Category::PHYSICAL)
                               ? attacker.effectiveAttack(ignoreStages)
                               : attacker.effectiveSpecial(ignoreStages);
    int defenseStat = (move.category == Category::PHYSICAL)
                          ? defender.effectiveDefense(ignoreStages)
                          : defender.effectiveSpecial(ignoreStages);

    if (halveDefense) {
        defenseStat = std::max(1, defenseStat / 2);
    }

    const double critMult = res.isCritical ? 2.0 : 1.0;
    const double base =
        (((2.0 * level * critMult / 5.0) + 2.0) * move.power * attackStat / defenseStat) / 50.0 + 2.0;

    const double stab =
        (move.type == attacker.type1() || move.type == attacker.type2()) ? 1.5 : 1.0;
    const double randomFactor = static_cast<double>(rng.nextInt(217, 255)) / 255.0;

    res.damage = std::max(1, static_cast<int>(base * stab * res.effectiveness * randomFactor));
    return res;
}

int DamageCalculator::calculateConfusionDamage(const Pokemon& attacker, BattleRng& rng) noexcept {
    const int level = attacker.level();
    const int attackStat = attacker.effectiveAttack(false);
    const int defenseStat = attacker.effectiveDefense(false);

    const double base =
        (((2.0 * level / 5.0) + 2.0) * 40.0 * attackStat / defenseStat) / 50.0 + 2.0;
    const double randomFactor = static_cast<double>(rng.nextInt(217, 255)) / 255.0;
    return std::max(1, static_cast<int>(base * randomFactor));
}

int DamageCalculator::expectedDamage(const Pokemon& attacker,
                                     const Pokemon& defender,
                                     const MoveSpec& move) noexcept {
    if (move.category == Category::STATUS) {
        return 0;
    }

    const float eff = TypeChart::getDualEffectiveness(move.type, defender.type1(), defender.type2());
    if (eff == 0.0f) {
        return 0;
    }

    switch (move.specialEffect) {
        case MoveEffect::FIXED_DAMAGE_CONST:
            return static_cast<int>(move.effectParam);
        case MoveEffect::FIXED_DAMAGE_LEVEL:
            return attacker.level();
        case MoveEffect::FIXED_DAMAGE_PSYWAVE:
            return attacker.level();
        case MoveEffect::FIXED_DAMAGE_HALF_HP:
            return std::max(1, defender.currentHP() / 2);
        case MoveEffect::OHKO:
            return (attacker.effectiveSpeed() >= defender.effectiveSpeed())
                       ? (defender.currentHP() * move.accuracy) / 100
                       : 0;
        default:
            break;
    }

    if (move.power == 0) {
        return 0;
    }

    const int level = attacker.level();
    const int attackStat = (move.category == Category::PHYSICAL)
                               ? attacker.effectiveAttack(false)
                               : attacker.effectiveSpecial(false);
    int defenseStat = (move.category == Category::PHYSICAL)
                          ? defender.effectiveDefense(false)
                          : defender.effectiveSpecial(false);
    if (move.specialEffect == MoveEffect::FAINT_USER) {
        defenseStat = std::max(1, defenseStat / 2);
    }

    const double base =
        (((2.0 * level / 5.0) + 2.0) * move.power * attackStat / defenseStat) / 50.0 + 2.0;
    const double stab =
        (move.type == attacker.type1() || move.type == attacker.type2()) ? 1.5 : 1.0;

    double hits = 1.0;
    if (move.specialEffect == MoveEffect::DOUBLE_HIT) hits = 2.0;
    else if (move.specialEffect == MoveEffect::MULTI_HIT) hits = 3.125;

    const double acc = (move.accuracy == 0) ? 1.0 : (static_cast<double>(move.accuracy) / 100.0);
    return static_cast<int>(base * stab * eff * 0.9255 * hits * acc);
}

} 
