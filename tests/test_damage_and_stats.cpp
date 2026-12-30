#include "DamageCalculator.hpp"
#include "Database.hpp"
#include "Pokemon.hpp"
#include "Rng.hpp"
#include <gtest/gtest.h>

using namespace pokesim;

TEST(DamageAndStats, StatStagesAreClampedAndActuallyScaleEffectiveStats) {
    Pokemon mewtwo = Pokedex::getSpecies(SpeciesId::Mewtwo);
    const int baseSpec = mewtwo.effectiveSpecial();

    // +2 Amnesia doubles Special
    EXPECT_EQ(mewtwo.applyStatChange(StatStage::SPECIAL, +2), +2);
    EXPECT_EQ(mewtwo.effectiveSpecial(), baseSpec * 2);

    // Clamping at +6 (4x base)
    mewtwo.applyStatChange(StatStage::SPECIAL, +10);
    EXPECT_EQ(mewtwo.statStage(StatStage::SPECIAL), +6);
    EXPECT_EQ(mewtwo.effectiveSpecial(), baseSpec * 4);

    // Clamping at -6 (0.25x base)
    mewtwo.resetStatStages();
    mewtwo.applyStatChange(StatStage::SPECIAL, -10);
    EXPECT_EQ(mewtwo.statStage(StatStage::SPECIAL), -6);
    EXPECT_EQ(mewtwo.effectiveSpecial(), std::max(1, baseSpec / 4));
}

TEST(DamageAndStats, StatStagesImpactCalculatedDamage) {
    Pokemon attacker = Pokedex::getSpecies(SpeciesId::Alakazam);
    Pokemon defender = Pokedex::getSpecies(SpeciesId::Snorlax);
    const MoveSpec& psychic = getMoveSpec(MoveId::Psychic);

    const int unboostedExpected = DamageCalculator::expectedDamage(attacker, defender, psychic);
    attacker.applyStatChange(StatStage::SPECIAL, +2);
    const int boostedExpected = DamageCalculator::expectedDamage(attacker, defender, psychic);

    EXPECT_GT(boostedExpected, unboostedExpected * 1.7);

    // Verify Defender Defense drop increases physical damage
    Pokemon machamp = Pokedex::getSpecies(SpeciesId::Machamp);
    const MoveSpec& strength = getMoveSpec(MoveId::Strength);
    const int normalPhys = DamageCalculator::expectedDamage(machamp, defender, strength);
    defender.applyStatChange(StatStage::DEFENSE, -2);
    const int debuffedPhys = DamageCalculator::expectedDamage(machamp, defender, strength);
    EXPECT_GT(debuffedPhys, normalPhys * 1.7);
}

TEST(DamageAndStats, BurnHalvesPhysicalAttackAndParalysisQuartersSpeed) {
    Pokemon dragonite = Pokedex::getSpecies(SpeciesId::Dragonite);
    const int baseAtk = dragonite.effectiveAttack();
    const int baseSpc = dragonite.effectiveSpecial();
    const int baseSpd = dragonite.effectiveSpeed();

    dragonite.setStatus(StatusCondition::BURN);
    EXPECT_EQ(dragonite.effectiveAttack(), baseAtk / 2);
    EXPECT_EQ(dragonite.effectiveSpecial(), baseSpc); // Burn does not affect Special

    dragonite.clearStatus();
    dragonite.setStatus(StatusCondition::PARALYSIS);
    EXPECT_EQ(dragonite.effectiveSpeed(), baseSpd / 4);
}

TEST(DamageAndStats, CriticalHitDoublesLevelAndIgnoresStatStages) {
    Pokemon attacker = Pokedex::getSpecies(SpeciesId::Charizard);
    Pokemon defender = Pokedex::getSpecies(SpeciesId::Blastoise);
    attacker.applyStatChange(StatStage::ATTACK, -4); // Heavily debuffed
    defender.applyStatChange(StatStage::DEFENSE, +4); // Heavily buffed

    const MoveSpec& slash = getMoveSpec(MoveId::Slash); // High crit
    BattleRng rng(12345);
    int minCrit = 999999;
    int maxNonCrit = 0;

    for (int i = 0; i < 400; ++i) {
        const DamageResult r = DamageCalculator::calculateDamage(attacker, defender, slash, rng);
        if (r.isCritical) {
            minCrit = std::min(minCrit, r.damage);
        } else {
            maxNonCrit = std::max(maxNonCrit, r.damage);
        }
    }

    EXPECT_LT(minCrit, 999999);
    EXPECT_GT(maxNonCrit, 0);
    // Because crits ignore -4 Atk and +4 Def, every crit must crush non-crits
    EXPECT_GT(minCrit, maxNonCrit * 4);
}

TEST(DamageAndStats, DeterministicRngProducesIdenticalDamageSequence) {
    const Pokemon p1 = Pokedex::getSpecies(SpeciesId::Zapdos);
    const Pokemon p2 = Pokedex::getSpecies(SpeciesId::Lapras);
    const MoveSpec& tbolt = getMoveSpec(MoveId::Thunderbolt);

    BattleRng r1(0x12345678ULL);
    BattleRng r2(0x12345678ULL);

    for (int i = 0; i < 100; ++i) {
        const auto d1 = DamageCalculator::calculateDamage(p1, p2, tbolt, r1);
        const auto d2 = DamageCalculator::calculateDamage(p1, p2, tbolt, r2);
        EXPECT_EQ(d1.damage, d2.damage);
        EXPECT_EQ(d1.isCritical, d2.isCritical);
        EXPECT_FLOAT_EQ(d1.effectiveness, d2.effectiveness);
    }
}
