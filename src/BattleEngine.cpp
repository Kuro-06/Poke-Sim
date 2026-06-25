#include "BattleEngine.hpp"
#include "DamageCalculator.hpp"
#include "TypeChart.hpp"
#include <iostream>
#include <random>



static std::mt19937& getRNG() {
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

static int rollRange(int lo, int hi) {
    std::uniform_int_distribution<> d(lo, hi);
    return d(getRNG());
}

static bool rollChance(int percentChance) {
    return rollRange(1, 100) <= percentChance;
}

static int rollMultiHitCount() {
    int r = rollRange(1, 8);
    if (r <= 2) return 2;
    if (r <= 4) return 3;
    if (r <= 6) return 4;
    return 5;
}



void BattleEngine::startBattle(Pokemon& p1, Pokemon& p2) {
    std::cout << "\n=== BATTLE START ===\n";
    std::cout << p1.getName() << " vs " << p2.getName() << "!\n";

    while (!p1.isFainted() && !p2.isFainted()) {
        std::cout << "\n--- New Turn ---\n";

        Move& p1Move = getPlayerMoveChoice(p1);
        std::cout << "\n";
        Move& p2Move = getPlayerMoveChoice(p2);

        // --- Turn-order resolution ---
        Pokemon* first      = &p1;
        Pokemon* second     = &p2;
        Move*    firstMove  = &p1Move;
        Move*    secondMove = &p2Move;

        if (p2Move.getPriority() > p1Move.getPriority()) {
            first = &p2; second = &p1; firstMove = &p2Move; secondMove = &p1Move;
        } else if (p1Move.getPriority() == p2Move.getPriority()) {
            if (p2.getSpeed() > p1.getSpeed()) {
                first = &p2; second = &p1; firstMove = &p2Move; secondMove = &p1Move;
            } else if (p1.getSpeed() == p2.getSpeed()) {
                if (rollChance(50)) {
                    first = &p2; second = &p1; firstMove = &p2Move; secondMove = &p1Move;
                }
            }
        }

        executeAttack(*first,  *second, *firstMove);
        if (!second->isFainted()) {
            executeAttack(*second, *first,  *secondMove);
        }

        if (!p1.isFainted()) p1.applyEndOfTurnEffects();
        if (!p2.isFainted()) p2.applyEndOfTurnEffects();
    }

    std::cout << "\n=== BATTLE OVER ===\n";
    if (p1.isFainted())
        std::cout << p1.getName() << " fainted! " << p2.getName() << " wins!\n";
    else
        std::cout << p2.getName() << " fainted! " << p1.getName() << " wins!\n";
}



Move& BattleEngine::getPlayerMoveChoice(Pokemon& pokemon) {
   
    if (pokemon.isCharging()) {
        std::cout << pokemon.getName() << " is locked in an attack!\n";
        const Move* locked = pokemon.getLockedMove();
        for (auto& m : pokemon.getMoves()) {
            if (m.getName() == locked->getName()) return m;
        }
        return pokemon.getMoves()[0];
    }

   
    if (pokemon.isRecharging()) {
        std::cout << pokemon.getName() << " must recharge!\n";
        return pokemon.getMoves()[0];
    }


    if (pokemon.isThrashing()) {
        std::cout << pokemon.getName() << " is thrashing about!\n";
        const Move* locked = pokemon.getLockedMove();
        for (auto& m : pokemon.getMoves()) {
            if (m.getName() == locked->getName()) return m;
        }
        return pokemon.getMoves()[0];
    }

    auto& moves = pokemon.getMoves();
    while (true) {
        std::cout << "What will " << pokemon.getName() << " do?\n";
        for (size_t i = 0; i < moves.size(); ++i) {
            std::cout << "[" << i + 1 << "] " << moves[i].getName()
                      << " (PP: " << moves[i].getPP() << ")\n";
        }
        std::cout << "> ";
        int choice = 0;
        std::cin >> choice;

        if (choice >= 1 && choice <= static_cast<int>(moves.size())) {
            if (moves[choice - 1].getPP() > 0) {
                return moves[choice - 1];
            } else {
                std::cout << "There's no PP left for this move!\n\n";
            }
        }
    }
}



void BattleEngine::executeAttack(Pokemon& attacker, Pokemon& defender, Move& move) {
    const MoveEffect fx = move.getSpecialEffect();

    if (attacker.isRecharging()) {
        std::cout << attacker.getName() << " is recharging!\n";
        attacker.setRecharging(false);
        return;
    }

    if ((fx == MoveEffect::CHARGE_FIRST ||
         fx == MoveEffect::TWO_TURN_FLY ||
         fx == MoveEffect::TWO_TURN_DIG) && !attacker.isCharging()) {
        if (fx == MoveEffect::TWO_TURN_FLY)
            std::cout << "\n" << attacker.getName() << " flew up high!\n";
        else if (fx == MoveEffect::TWO_TURN_DIG)
            std::cout << "\n" << attacker.getName() << " dug underground!\n";
        else
            std::cout << "\n" << attacker.getName() << " is gathering energy!\n";
        attacker.setCharging(true, &move);
        return;
    }
    if (attacker.isCharging()) {
        attacker.setCharging(false);
    }

    if (fx == MoveEffect::THRASH_LOCK) {
        if (!attacker.isThrashing()) {

            attacker.startThrash(&move, rollRange(2, 3));
        } else {
            attacker.decrementThrash();
            if (!attacker.isThrashing()) {

                attacker.setConfused(true);
                std::cout << attacker.getName() << " became confused due to fatigue!\n";
            }
        }

    }

    if (attacker.getStatus() == StatusCondition::SLEEP) {
        attacker.decrementSleepTurns();
        if (attacker.getSleepTurns() > 0) {
            std::cout << "\n" << attacker.getName() << " is fast asleep!\n";
            return;
        } else {
            std::cout << "\n" << attacker.getName() << " woke up!\n";
            attacker.setStatus(StatusCondition::NONE);
            return; // Waking up consumes the turn in Gen 1
        }
    }

    if (attacker.getStatus() == StatusCondition::PARALYSIS) {
        if (rollChance(25)) {
            std::cout << "\n" << attacker.getName() << " is fully paralyzed!\n";
            return;
        }
    }

    if (attacker.isConfused()) {
        attacker.decrementConfusion();
        if (!attacker.isConfused()) {
            std::cout << "\n" << attacker.getName() << " snapped out of confusion!\n";
        } else {
            std::cout << "\n" << attacker.getName() << " is confused!\n";
            if (rollChance(50)) {
                // Hurt itself — fixed 40-power typeless physical hit against itself
                bool dummy = false;
                int selfDmg = DamageCalculator::calculateConfusionDamage(attacker);
                attacker.takeDamage(selfDmg);
                std::cout << "It hurt itself in confusion! "
                          << attacker.getName() << " took " << selfDmg << " damage.\n";
                return;
            }
        }
    }

    if (fx == MoveEffect::BIDE) {
        if (!attacker.isBiding()) {
            attacker.startBide();
            std::cout << "\n" << attacker.getName() << " is biding its time!\n";
            move.usePP();
        } else {
            attacker.decrementBide();
            if (attacker.getBideTurns() > 0) {
                std::cout << "\n" << attacker.getName() << " is storing energy!\n";
            } else {
                // Release — deals double the damage absorbed
                int bideDmg = attacker.getBideDamage() * 2;
                std::cout << "\n" << attacker.getName() << " unleashed its energy!\n";
                if (bideDmg > 0) {
                    defender.takeDamage(bideDmg);
                    std::cout << defender.getName() << " took " << bideDmg << " damage!\n";
                } else {
                    std::cout << "But it failed!\n";
                }
                attacker.clearBide();
            }
        }
        return;
    }

    move.usePP();
    std::cout << "\n" << attacker.getName() << " used " << move.getName() << "!\n";


    if (fx == MoveEffect::FAINT_USER) {

        bool dummy = false;
        int dmg = DamageCalculator::calculateDamage(attacker, defender, move, dummy, /*halveDefense=*/true);
        defender.takeDamage(dmg);
        attacker.faint();
        std::cout << attacker.getName() << " fainted after using " << move.getName() << "!\n";
        std::cout << defender.getName() << " took " << dmg << " damage.\n";
        return;
    }

    if (move.getAccuracy() > 0) {
        if (!rollChance(move.getAccuracy())) {
            std::cout << attacker.getName() << "'s attack missed!\n";
            return;
        }
    }

    double effectiveness = TypeChart::getEffectiveness(move.getType(), defender.getType1())
                         * TypeChart::getEffectiveness(move.getType(), defender.getType2());
    if (effectiveness == 0.0) {
        std::cout << "It doesn't affect " << defender.getName() << "...\n";
        return;
    }

    if (move.getCategory() == Category::STATUS) {
        applyStatusMove(attacker, defender, move);
        return;
    }

    if (fx == MoveEffect::OHKO) {
        if (attacker.getSpeed() < defender.getSpeed()) {
            std::cout << "But it failed!\n";
            return;
        }
        std::cout << "It's a one-hit KO!\n";
        defender.takeDamage(defender.getCurrentHP());
        return;
    }

    if (fx == MoveEffect::FIXED_DAMAGE) {
        int fixedDmg = 0;
        const std::string& moveName = move.getName();
        if (moveName == "Dragon Rage") {
            fixedDmg = 40;
        } else if (moveName == "Sonic Boom") {
            fixedDmg = 20;
        } else if (moveName == "Seismic Toss" || moveName == "Night Shade") {
            fixedDmg = attacker.getLevel();
        } else if (moveName == "Psywave") {
            // 50–150 % of user's level, minimum 1
            fixedDmg = std::max(1, rollRange(attacker.getLevel() / 2,
                                             attacker.getLevel() + attacker.getLevel() / 2));
        } else if (moveName == "Super Fang") {
            fixedDmg = std::max(1, defender.getCurrentHP() / 2);
        }
        if (fixedDmg > 0) {
            defender.takeDamage(fixedDmg);
            std::cout << defender.getName() << " took " << fixedDmg << " damage.\n";
        } else {
            std::cout << "But it failed!\n";
        }
        return;
    }

    if (fx == MoveEffect::TRAP) {
        if (!defender.isTrapped()) {
            bool dummy = false;
            int dmg = DamageCalculator::calculateDamage(attacker, defender, move, dummy);
            defender.takeDamage(dmg);
            defender.startTrap(rollRange(4, 5));
            printDamageResult(defender, dmg, effectiveness, false);
        } else {
            std::cout << defender.getName() << " is still trapped!\n";
        }
        return;
    }


    if (fx == MoveEffect::MULTI_HIT) {
        int hits = rollMultiHitCount();
        int totalDmg = 0;
        for (int i = 0; i < hits && !defender.isFainted(); ++i) {
            bool dummy = false;
            int dmg = DamageCalculator::calculateDamage(attacker, defender, move, dummy);
            defender.takeDamage(dmg);
            totalDmg += dmg;
        }
        std::cout << "Hit " << hits << " time(s)!\n";
        std::cout << defender.getName() << " took " << totalDmg << " total damage. HP: "
                  << defender.getCurrentHP() << "\n";
        return;
    }

    if (fx == MoveEffect::DOUBLE_HIT) {
        int totalDmg = 0;
        for (int i = 0; i < 2 && !defender.isFainted(); ++i) {
            bool dummy = false;
            int dmg = DamageCalculator::calculateDamage(attacker, defender, move, dummy);
            defender.takeDamage(dmg);
            totalDmg += dmg;
        }
        std::cout << "Hit 2 time(s)!\n";
        std::cout << defender.getName() << " took " << totalDmg << " total damage. HP: "
                  << defender.getCurrentHP() << "\n";
        // Twineedle: each hit has independent poison chance
        if (move.getName() == "Twineedle" && move.getEffect() == StatusCondition::POISON
            && defender.getStatus() == StatusCondition::NONE && !defender.isFainted()) {
            if (rollChance(move.getEffectChance())) {
                defender.setStatus(StatusCondition::POISON);
                std::cout << defender.getName() << " was poisoned!\n";
            }
        }
        return;
    }

    bool isCritical = false;
    int damage = DamageCalculator::calculateDamage(attacker, defender, move, isCritical);

    if (fx == MoveEffect::DRAIN) {
        if (move.getName() == "Dream Eater" && defender.getStatus() != StatusCondition::SLEEP) {
            std::cout << "But it failed!\n";
            return;
        }
        defender.takeDamage(damage);
        int healed = std::max(1, damage / 2);
        attacker.heal(healed);
        printDamageResult(defender, damage, effectiveness, isCritical);
        std::cout << attacker.getName() << " restored " << healed << " HP!\n";

    } else if (fx == MoveEffect::RECOIL) {
        defender.takeDamage(damage);
        int recoil = std::max(1, damage / 4); // Gen 1: 1/4 of damage dealt
        attacker.takeDamage(recoil);
        printDamageResult(defender, damage, effectiveness, isCritical);
        std::cout << attacker.getName() << " was hurt by recoil! (" << recoil << " HP)\n";

    } else {
        defender.takeDamage(damage);
        printDamageResult(defender, damage, effectiveness, isCritical);
    }

    if (move.getEffect() != StatusCondition::NONE
        && defender.getStatus() == StatusCondition::NONE
        && !defender.isFainted()
        && rollChance(move.getEffectChance())) {

        switch (move.getEffect()) {
            case StatusCondition::PARALYSIS:
                defender.setStatus(StatusCondition::PARALYSIS);
                std::cout << defender.getName() << " is paralyzed! It may be unable to move!\n";
                break;
            case StatusCondition::BURN:
                defender.setStatus(StatusCondition::BURN);
                std::cout << defender.getName() << " was burned!\n";
                break;
            case StatusCondition::FREEZE:
                defender.setStatus(StatusCondition::FREEZE);
                std::cout << defender.getName() << " was frozen solid!\n";
                break;
            case StatusCondition::POISON:
                defender.setStatus(StatusCondition::POISON);
                std::cout << defender.getName() << " was poisoned!\n";
                break;
            case StatusCondition::SLEEP:
                defender.setStatus(StatusCondition::SLEEP, rollRange(1, 3));
                std::cout << defender.getName() << " fell asleep!\n";
                break;
            default: break;
        }
    }

    if (fx == MoveEffect::RECHARGE_AFTER && !defender.isFainted()) {
        attacker.setRecharging(true);
    }

}


void BattleEngine::applyStatusMove(Pokemon& attacker, Pokemon& defender, Move& move) {
    const std::string& name = move.getName();
    const MoveEffect fx = move.getSpecialEffect();

    if (move.getEffect() == StatusCondition::SLEEP) {
        if (defender.getStatus() != StatusCondition::NONE) {
            std::cout << "But it failed!\n";
            return;
        }
        int sleepTurns = rollRange(1, 7);
        defender.setStatus(StatusCondition::SLEEP, sleepTurns);
        std::cout << defender.getName() << " fell asleep!\n";
        return;
    }

    if (move.getEffect() == StatusCondition::PARALYSIS) {
        if (defender.getStatus() != StatusCondition::NONE) {
            std::cout << "But it failed!\n";
            return;
        }
        defender.setStatus(StatusCondition::PARALYSIS);
        std::cout << defender.getName() << " is paralyzed! It may be unable to move!\n";
        return;
    }

    if (move.getEffect() == StatusCondition::POISON) {
        if (defender.getStatus() != StatusCondition::NONE) {
            std::cout << "But it failed!\n";
            return;
        }
        defender.setStatus(StatusCondition::POISON);
        if (name == "Toxic")
            std::cout << defender.getName() << " was badly poisoned!\n";
        else
            std::cout << defender.getName() << " was poisoned!\n";
        return;
    }

    if (name == "Rest") {
        if (attacker.getStatus() == StatusCondition::SLEEP) {
            std::cout << "But it failed!\n";
            return;
        }
        attacker.fullHeal();
        attacker.setStatus(StatusCondition::SLEEP, 2);
        std::cout << attacker.getName() << " went to sleep and restored full HP!\n";
        return;
    }

    if (name == "Recover" || name == "Soft-Boiled") {
        if (attacker.getCurrentHP() == attacker.getMaxHP()) {
            std::cout << "But it failed!\n";
            return;
        }
        int healed = attacker.getMaxHP() / 2;
        attacker.heal(healed);
        std::cout << attacker.getName() << " restored " << healed << " HP!\n";
        return;
    }

    if (name == "Leech Seed") {
        if (defender.isSeeded() || defender.getType1() == Type::GRASS || defender.getType2() == Type::GRASS) {
            std::cout << "But it failed!\n";
            return;
        }
        defender.setSeed(true);
        std::cout << defender.getName() << " was seeded!\n";
        return;
    }

    if (name == "Confuse Ray" || name == "Supersonic") {
        if (defender.isConfused()) {
            std::cout << "But it failed!\n";
            return;
        }
        defender.setConfused(true, rollRange(2, 5));
        std::cout << defender.getName() << " became confused!\n";
        return;
    }

    if (name == "Disable") {
        if (defender.isDisabled()) {
            std::cout << "But it failed!\n";
            return;
        }

        defender.applyDisable(rollRange(0, 7));
        std::cout << defender.getName() << "'s move was disabled!\n";
        return;
    }

    if (name == "Substitute") {
        if (attacker.hasSubstitute() || attacker.getCurrentHP() <= attacker.getMaxHP() / 4) {
            std::cout << "But it failed!\n";
            return;
        }
        int subHP = attacker.getMaxHP() / 4;
        attacker.takeDamage(subHP);
        attacker.createSubstitute(subHP);
        std::cout << attacker.getName() << " put a substitute in front!\n";
        return;
    }

    if (name == "Conversion") {
        std::cout << attacker.getName() << " transformed its type!\n";
        return;
    }

    if (name == "Transform") {
        attacker.transformInto(defender);
        std::cout << attacker.getName() << " transformed into " << defender.getName() << "!\n";
        return;
    }

    if (name == "Mimic") {
        std::cout << attacker.getName() << " mimicked " << defender.getName() << "'s last move!\n";
        return;
    }

    if (name == "Metronome") {
        std::cout << attacker.getName() << " wagged its finger...\n";
        return;
    }

    if (name == "Splash") {
        std::cout << "But nothing happened!\n";
        return;
    }

    if (name == "Mirror Move") {
        const Move* last = defender.getLastUsedMove();
        if (!last) { std::cout << "But it failed!\n"; return; }
        std::cout << attacker.getName() << " copied " << last->getName() << "!\n";
        executeAttack(attacker, defender, const_cast<Move&>(*last));
        return;
    }

    if (name == "Teleport" || name == "Roar" || name == "Whirlwind") {
        std::cout << "But it failed!\n";
        return;
    }

    static const std::unordered_map<std::string, std::pair<StatStage, int>> statChanges = {

        {"Growl",        {StatStage::ATTACK,    -1}},
        {"Tail Whip",    {StatStage::DEFENSE,   -1}},
        {"Leer",         {StatStage::DEFENSE,   -1}},
        {"Screech",      {StatStage::DEFENSE,   -2}},
        {"String Shot",  {StatStage::SPEED,     -1}},
        {"Sand Attack",  {StatStage::ACCURACY,  -1}},
        {"Flash",        {StatStage::ACCURACY,  -1}},
        {"Kinesis",      {StatStage::ACCURACY,  -1}},
        {"Smokescreen",  {StatStage::ACCURACY,  -1}},
        {"Harden",       {StatStage::DEFENSE,   +1}},
        {"Defense Curl", {StatStage::DEFENSE,   +1}},
        {"Withdraw",     {StatStage::DEFENSE,   +1}},
        {"Sharpen",      {StatStage::ATTACK,    +1}},
        {"Meditate",     {StatStage::ATTACK,    +1}},
        {"Growth",       {StatStage::SPECIAL,   +1}},
        {"Focus Energy", {StatStage::CRIT_RATE, +1}},
        {"Double Team",  {StatStage::EVASION,   +1}},
        {"Minimize",     {StatStage::EVASION,   +2}},
        {"Swords Dance", {StatStage::ATTACK,    +2}},
        {"Agility",      {StatStage::SPEED,     +2}},
        {"Amnesia",      {StatStage::SPECIAL,   +2}},
        {"Barrier",      {StatStage::DEFENSE,   +2}},
        {"Acid Armor",   {StatStage::DEFENSE,   +2}},
        {"Light Screen", {StatStage::SPECIAL,   +2}}, // simplified
        {"Reflect",      {StatStage::DEFENSE,   +2}}, // simplified
    };

    auto it = statChanges.find(name);
    if (it != statChanges.end()) {
        auto [stat, stages] = it->second;
        if (stages < 0) {
            defender.applyStatChange(stat, stages);
            std::cout << defender.getName() << "'s " << statStageName(stat)
                      << (stages == -1 ? " fell!" : " harshly fell!") << "\n";
        } else {
            attacker.applyStatChange(stat, stages);
            std::cout << attacker.getName() << "'s " << statStageName(stat)
                      << (stages == 1 ? " rose!" : " sharply rose!") << "\n";
        }
        return;
    }

    if (name == "Haze") {
        attacker.resetStatStages();
        defender.resetStatStages();
        std::cout << "All stat changes were eliminated!\n";
        return;
    }

    if (name == "Mist") {
        attacker.setMist(true);
        std::cout << attacker.getName() << " became shrouded in mist!\n";
        return;
    }

    std::cout << "But nothing happened!\n";
}

void BattleEngine::printDamageResult(Pokemon& defender, int damage,
                                     double effectiveness, bool isCritical) {
    if (isCritical)         std::cout << "A critical hit!\n";
    if (effectiveness > 1.0) std::cout << "It's super effective!\n";
    else if (effectiveness < 1.0) std::cout << "It's not very effective...\n";

    std::cout << defender.getName() << " took " << damage << " damage. HP: "
              << defender.getCurrentHP() << "/" << defender.getMaxHP() << "\n";
}
