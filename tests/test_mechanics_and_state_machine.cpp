#include "Agent.hpp"
#include "BattleEngine.hpp"
#include "BattleEvents.hpp"
#include "Database.hpp"
#include <gtest/gtest.h>
#include <sstream>

using namespace pokesim;

TEST(Mechanics, RestHealsAndSleepsAttackerNotDefender) {
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    Pokemon lapras = Pokedex::getSpecies(SpeciesId::Lapras);
    snorlax.addMove(MoveId::Rest);
    lapras.addMove(MoveId::Splash);

    snorlax.takeDamage(100);
    ASSERT_LT(snorlax.currentHP(), snorlax.maxHP());

    BattleState state(snorlax, lapras, 42);
    BattleEngine::stepTurn(state, 0, 0);

    EXPECT_EQ(state.p1.currentHP(), state.p1.maxHP());
    EXPECT_EQ(state.p1.status(), StatusCondition::SLEEP);
    EXPECT_EQ(state.p1.sleepTurns(), 2);
    EXPECT_EQ(state.p2.status(), StatusCondition::NONE);
}

TEST(Mechanics, FreezeBlocksActionsAndFireAttackThawsDefender) {
    Pokemon mewtwo = Pokedex::getSpecies(SpeciesId::Mewtwo);
    Pokemon charizard = Pokedex::getSpecies(SpeciesId::Charizard);
    mewtwo.addMove(MoveId::Psychic);
    charizard.addMove(MoveId::Splash);
    charizard.addMove(MoveId::Ember);
    mewtwo.setStatus(StatusCondition::FREEZE);

    BattleState state(mewtwo, charizard, 100);
    const int charHPBefore = state.p2.currentHP();

    // Turn 1: Frozen Mewtwo tries Psychic, Charizard uses Splash -> Charizard takes 0 damage.
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_EQ(state.p2.currentHP(), charHPBefore);
    EXPECT_EQ(state.p1.status(), StatusCondition::FREEZE);

    // Turn 2: Charizard hits frozen Mewtwo with Ember (100% acc Fire move) -> thaws Mewtwo.
    BattleEngine::stepTurn(state, 0, 1);
    EXPECT_EQ(state.p1.status(), StatusCondition::NONE);
}

TEST(Mechanics, FlyGrantsSemiInvulnerabilityOnTurnOneAndStrikesOnTurnTwo) {
    Pokemon charizard = Pokedex::getSpecies(SpeciesId::Charizard);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    charizard.addMove(MoveId::Fly);
    snorlax.addMove(MoveId::BodySlam);

    BattleState state(charizard, snorlax, 77);
    const int charHPBefore = state.p1.currentHP();
    const int snorlaxHPBefore = state.p2.currentHP();

    // Turn 1: Faster Charizard flies up; Snorlax's Body Slam must miss!
    VectorEventSink sink;
    BattleEngine::stepTurn(state, 0, 0, &sink);
    EXPECT_TRUE(state.p1.isCharging());
    EXPECT_TRUE(state.p1.isSemiInvulnerable());
    EXPECT_EQ(state.p1.currentHP(), charHPBefore);
    EXPECT_EQ(state.p2.currentHP(), snorlaxHPBefore);

    // Turn 2: Charizard is locked into Fly, lands the hit, clears semi-invulnerability.
    EXPECT_EQ(BattleEngine::forcedMoveSlot(state.p1), 0U);
    BattleEngine::stepTurn(state, 0, 0, &sink);
    EXPECT_FALSE(state.p1.isCharging());
    EXPECT_FALSE(state.p1.isSemiInvulnerable());
    EXPECT_LT(state.p2.currentHP(), snorlaxHPBefore);
}

TEST(Mechanics, LeechSeedDrainsDefenderAndHealsAttacker) {
    Pokemon venusaur = Pokedex::getSpecies(SpeciesId::Venusaur);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    venusaur.addMove(MoveId::LeechSeed);
    snorlax.addMove(MoveId::Splash);
    venusaur.takeDamage(50);

    BattleState state(venusaur, snorlax, 1);
    const int venHPBefore = state.p1.currentHP();
    const int snorlaxHPBefore = state.p2.currentHP();

    // Seed 1 guarantees 90% accuracy hits (or verify seeded)
    BattleEngine::stepTurn(state, 0, 0);
    ASSERT_TRUE(state.p2.isSeeded());
    EXPECT_LT(state.p2.currentHP(), snorlaxHPBefore);
    EXPECT_GT(state.p1.currentHP(), venHPBefore);
}

TEST(Mechanics, DisableBlocksMoveSlotAndStruggleFallbackPreventsSoftlock) {
    Pokemon alakazam = Pokedex::getSpecies(SpeciesId::Alakazam);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    alakazam.addMove(MoveId::Disable);
    snorlax.addMove(MoveId::Splash); // Only 1 move!

    BattleState state(alakazam, snorlax, 5);
    const int alakazamHPBefore = state.p1.currentHP();

    // Turn 1: Faster Alakazam disables Snorlax's only move; Snorlax must Struggle!
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_TRUE(state.p2.isDisabled());
    EXPECT_EQ(state.p2.disabledMoveSlot(), 0);
    EXPECT_FALSE(state.p2.canUseMoveSlot(0));
    EXPECT_EQ(BattleEngine::forcedMoveSlot(state.p2), kStruggleSlot);

    // Turn 2: Snorlax has no usable moves and executes Struggle, dealing damage & taking recoil.
    const int snorlaxHPBefore = state.p2.currentHP();
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_LT(state.p1.currentHP(), alakazamHPBefore);
    EXPECT_LT(state.p2.currentHP(), snorlaxHPBefore);
}

TEST(Mechanics, BideLocksAcrossTurnsAndUnleashesDoubleDamage) {
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    Pokemon dragonite = Pokedex::getSpecies(SpeciesId::Dragonite);
    snorlax.addMove(MoveId::Bide);
    dragonite.addMove(MoveId::DragonRage); // Always 40 damage

    BattleState state(snorlax, dragonite, 11);
    const int dragHPBefore = state.p2.currentHP();

    // Turn 1: Dragonite hits for 40, Snorlax starts Bide
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_TRUE(state.p1.isBiding());
    EXPECT_EQ(BattleEngine::forcedMoveSlot(state.p1), 0U);

    // Turn 2: Dragonite hits for 40 (recorded by Bide), Snorlax stores
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_TRUE(state.p1.isBiding());
    EXPECT_EQ(state.p1.bideDamage(), 40U);

    // Turn 3: Dragonite hits for 40 (total 80 absorbed), Snorlax unleashes 160 damage!
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_FALSE(state.p1.isBiding());
    EXPECT_EQ(dragHPBefore - state.p2.currentHP(), std::min(dragHPBefore, 160));
}

TEST(Mechanics, MirrorMoveCopiesDefendersLastUsedMove) {
    Pokemon pidgeot = Pokedex::getSpecies(SpeciesId::Pidgeot);
    Pokemon dragonite = Pokedex::getSpecies(SpeciesId::Dragonite);
    pidgeot.addMove(MoveId::MirrorMove);
    dragonite.addMove(MoveId::DragonRage); // Fixed 40 dmg

    BattleState state(pidgeot, dragonite, 9);
    // Make Dragonite faster so it acts first and sets lastUsedMove
    state.p2.applyStatChange(StatStage::SPEED, +2);
    const int dragHPBefore = state.p2.currentHP();

    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_EQ(state.p2.lastUsedMove(), MoveId::DragonRage);
    EXPECT_EQ(dragHPBefore - state.p2.currentHP(), 40);
}

TEST(Mechanics, ValueCopyMidChargeHasNoDanglingPointerOrSharedState) {
    Pokemon charizard = Pokedex::getSpecies(SpeciesId::Charizard);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    charizard.addMove(MoveId::SolarBeam);
    snorlax.addMove(MoveId::Splash);

    BattleState original(charizard, snorlax, 42);
    BattleEngine::stepTurn(original, 0, 0);
    ASSERT_TRUE(original.p1.isCharging());
    ASSERT_EQ(original.p1.lockedMoveSlot(), 0);

    // Clone by value (simulating MCTS/search branching), mutate clone, verify original untouched.
    BattleState clone = original;
    BattleEngine::stepTurn(clone, 0, 0);
    EXPECT_FALSE(clone.p1.isCharging());
    EXPECT_LT(clone.p2.currentHP(), original.p2.currentHP());
    EXPECT_TRUE(original.p1.isCharging());
    EXPECT_EQ(original.p2.currentHP(), original.p2.maxHP());
}

TEST(Mechanics, SubstituteAbsorbsDamageAndBreaksCleanly) {
    Pokemon jolteon = Pokedex::getSpecies(SpeciesId::Jolteon);
    Pokemon dragonite = Pokedex::getSpecies(SpeciesId::Dragonite);
    jolteon.addMove(MoveId::Substitute);
    dragonite.addMove(MoveId::DragonRage); // Fixed 40 dmg

    BattleState state(jolteon, dragonite, 21);
    const int expectedSubHP = state.p1.maxHP() / 4; // 125 / 4 = 31

    // Faster Jolteon creates Substitute (31 HP), Dragon Rage (40 dmg) breaks it without hurting Jolteon further.
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_FALSE(state.p1.hasSubstitute());
    EXPECT_EQ(state.p1.currentHP(), state.p1.maxHP() - expectedSubHP);
}

TEST(Mechanics, MistBlocksEnemyStatDropsAndHazeResetsStages) {
    Pokemon vaporeon = Pokedex::getSpecies(SpeciesId::Vaporeon);
    Pokemon alakazam = Pokedex::getSpecies(SpeciesId::Alakazam);
    vaporeon.addMove(MoveId::Mist);
    vaporeon.addMove(MoveId::Haze);
    alakazam.addMove(MoveId::Screech);
    alakazam.addMove(MoveId::Amnesia);

    BattleState state(vaporeon, alakazam, 33);
    state.p1.applyStatChange(StatStage::SPEED, +4); // Vaporeon moves first

    // Turn 1: Vaporeon uses Mist; Alakazam's Screech is blocked!
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_TRUE(state.p1.mistActive());
    EXPECT_EQ(state.p1.statStage(StatStage::DEFENSE), 0);

    // Turn 2: Alakazam boosts Amnesia (+2 Special), Vaporeon uses Haze -> resets both!
    BattleEngine::stepTurn(state, 1, 1);
    // Vaporeon acted first (Haze), then Alakazam boosted Amnesia -> step one more Haze turn
    BattleEngine::stepTurn(state, 1, 0);
    EXPECT_EQ(state.p2.statStage(StatStage::SPECIAL), 0);
    EXPECT_FALSE(state.p1.mistActive());
}

TEST(Mechanics, HyperBeamRequiresRechargeUnlessTargetFaints) {
    Pokemon tauros = Pokedex::getSpecies(SpeciesId::Tauros);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    tauros.addMove(MoveId::HyperBeam);
    snorlax.addMove(MoveId::Splash);

    // Case 1: Target survives -> attacker must recharge next turn
    BattleState state1(tauros, snorlax, 100);
    BattleEngine::stepTurn(state1, 0, 0);
    if (state1.p2.currentHP() < state1.p2.maxHP() && !state1.p2.isFainted()) {
        EXPECT_TRUE(state1.p1.isRecharging());
        const int hpBeforeRecharge = state1.p2.currentHP();
        BattleEngine::stepTurn(state1, 0, 0);
        EXPECT_FALSE(state1.p1.isRecharging());
        EXPECT_EQ(state1.p2.currentHP(), hpBeforeRecharge);
    }

    // Case 2: Target faints from Hyper Beam -> Gen 1 skips recharge
    Pokemon diglett = Pokedex::getSpecies(SpeciesId::Diglett);
    diglett.addMove(MoveId::Splash);
    BattleState state2(tauros, diglett, 100);
    BattleEngine::stepTurn(state2, 0, 0);
    ASSERT_TRUE(state2.p2.isFainted());
    EXPECT_FALSE(state2.p1.isRecharging());
}

TEST(Mechanics, CounterReflectsDoublePhysicalDamageTakenSameTurn) {
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    Pokemon tauros = Pokedex::getSpecies(SpeciesId::Tauros);
    snorlax.addMove(MoveId::Counter);
    tauros.addMove(MoveId::Tackle); // Physical 40 power

    BattleState state(snorlax, tauros, 42);
    const int snorlaxStartHP = state.p1.currentHP();
    const int taurosStartHP = state.p2.currentHP();

    // Faster Tauros hits Snorlax with Tackle; slower Counter (priority -1) reflects 2x damage.
    BattleEngine::stepTurn(state, 0, 0);
    const int dmgTaken = snorlaxStartHP - state.p1.currentHP();
    ASSERT_GT(dmgTaken, 0);
    EXPECT_EQ(taurosStartHP - state.p2.currentHP(), std::min(taurosStartHP, dmgTaken * 2));
}

TEST(Mechanics, DreamEaterFailsOnAwakeTargetAndDrainsSleepingTarget) {
    Pokemon gengar = Pokedex::getSpecies(SpeciesId::Gengar);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    gengar.addMove(MoveId::DreamEater);
    snorlax.addMove(MoveId::Splash);
    gengar.takeDamage(50);

    // Target awake -> fails, zero damage & zero heal
    BattleState awakeState(gengar, snorlax, 7);
    BattleEngine::stepTurn(awakeState, 0, 0);
    EXPECT_EQ(awakeState.p2.currentHP(), awakeState.p2.maxHP());
    EXPECT_EQ(awakeState.p1.currentHP(), gengar.currentHP());

    // Target asleep -> deals damage and heals Gengar
    snorlax.setStatus(StatusCondition::SLEEP, 3);
    BattleState sleepState(gengar, snorlax, 7);
    BattleEngine::stepTurn(sleepState, 0, 0);
    EXPECT_LT(sleepState.p2.currentHP(), snorlax.maxHP());
    EXPECT_GT(sleepState.p1.currentHP(), gengar.currentHP());
}

TEST(Mechanics, ExplosionHalvesDefenseAndFaintsUser) {
    Pokemon golem = Pokedex::getSpecies(SpeciesId::Golem);
    Pokemon snorlax = Pokedex::getSpecies(SpeciesId::Snorlax);
    golem.addMove(MoveId::Explosion);
    snorlax.addMove(MoveId::Splash);

    BattleState state(golem, snorlax, 19);
    BattleEngine::stepTurn(state, 0, 0);
    EXPECT_TRUE(state.p1.isFainted());
    EXPECT_LT(state.p2.currentHP(), state.p2.maxHP() / 2);
}

TEST(Mechanics, CliAgentHandlesInvalidInputAndEofWithoutInfiniteLoop) {
    Pokemon charizard = Pokedex::getSpecies(SpeciesId::Charizard);
    Pokemon mewtwo = Pokedex::getSpecies(SpeciesId::Mewtwo);
    charizard.addMove(MoveId::Flamethrower);
    charizard.addMove(MoveId::Slash);
    mewtwo.addMove(MoveId::Psychic);

    BattleState state(charizard, mewtwo, 1);

    // Non-numeric junk followed by valid choice "2"
    std::istringstream inValid("abc\n99\n2\n");
    std::ostringstream outValid;
    CliAgent cliValid(inValid, outValid);
    EXPECT_EQ(cliValid.chooseMove(state, 0), 1U);

    // Immediate EOF falls back cleanly to first usable slot
    std::istringstream inEof("");
    std::ostringstream outEof;
    CliAgent cliEof(inEof, outEof);
    EXPECT_EQ(cliEof.chooseMove(state, 0), 0U);
}

