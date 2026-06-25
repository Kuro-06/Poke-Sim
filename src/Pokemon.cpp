#include "Pokemon.hpp"
#include <iostream>
#include <utility>

Pokemon::Pokemon(std::string name, Type type1, Type type2, int maxHP, int attack, int defense, int specialStat, int speed)
    : name(std::move(name)), type1(type1), type2(type2), level(50), maxHP(maxHP), currentHP(maxHP),
      attack(attack), defense(defense), specialStat(specialStat), speed(speed), status(StatusCondition::NONE),
      sleepTurns(0), rechargingState(false), chargingState(false), lockedMove(nullptr) {}

// Basic Getters
std::string Pokemon::getName() const { return name; }
Type Pokemon::getType1() const { return type1; }
Type Pokemon::getType2() const { return type2; }
int Pokemon::getLevel() const { return level; }
int Pokemon::getMaxHP() const { return maxHP; }
int Pokemon::getCurrentHP() const { return currentHP; }
int Pokemon::getAttack() const { return (status == StatusCondition::BURN) ? attack / 2 : attack; }
int Pokemon::getDefense() const { return defense; }
int Pokemon::getSpecialStat() const { return specialStat; }
int Pokemon::getSpeed() const { return (status == StatusCondition::PARALYSIS) ? speed / 4 : speed; }

std::vector<Move>& Pokemon::getMoves() { return knownMoves; }
void Pokemon::addMove(const Move& move) { if (knownMoves.size() < 4) knownMoves.push_back(move); }

// HP Management
void Pokemon::takeDamage(int amount) {
    if (substituteHP > 0) {
        substituteHP -= amount;
        if (substituteHP <= 0) {
            substituteHP = 0;
            std::cout << name << "'s substitute broke!\n";
        }
        return;
    }
    if (bideTurns > 0) bideDamageAmount += amount;
    currentHP -= amount;
    if (currentHP < 0) currentHP = 0;
}
void Pokemon::heal(int amount) { currentHP += amount; if (currentHP > maxHP) currentHP = maxHP; }
void Pokemon::fullHeal() { currentHP = maxHP; status = StatusCondition::NONE; sleepTurns = 0; }
void Pokemon::faint() { currentHP = 0; }
bool Pokemon::isFainted() const { return currentHP == 0; }

// Status Management
StatusCondition Pokemon::getStatus() const { return status; }
void Pokemon::setStatus(StatusCondition newStatus, int turns) {
    if (status == StatusCondition::NONE || newStatus == StatusCondition::NONE) {
        status = newStatus;
        sleepTurns = (newStatus == StatusCondition::SLEEP) ? turns : 0;
    }
}
int Pokemon::getSleepTurns() const { return sleepTurns; }
void Pokemon::decrementSleepTurns() { if (sleepTurns > 0) sleepTurns--; }

void Pokemon::applyEndOfTurnEffects() {
    if (status == StatusCondition::BURN || status == StatusCondition::POISON) {
        int damage = maxHP / 16;
        takeDamage(damage == 0 ? 1 : damage);
        std::cout << name << " is hurt by its condition! HP left: " << currentHP << "\n";
    }
    if (seeded) {
        int damage = maxHP / 16;
        takeDamage(damage == 0 ? 1 : damage);
        std::cout << name << "'s health is sapped by Leech Seed!\n";
    }
    if (trapTurns > 0) {
        takeDamage(maxHP / 16);
        trapTurns--;
        std::cout << name << " is trapped and hurt!\n";
    }
}

// State Machine Locks
bool Pokemon::isRecharging() const { return rechargingState; }
void Pokemon::setRecharging(bool state) { rechargingState = state; }
bool Pokemon::isCharging() const { return chargingState; }
void Pokemon::setCharging(bool state, const Move* move) { chargingState = state; lockedMove = move; }
const Move* Pokemon::getLockedMove() const { return lockedMove; }

// Volatiles
bool Pokemon::isThrashing() const { return thrashTurns > 0; }
void Pokemon::startThrash(const Move* move, int turns) { lockedMove = move; thrashTurns = turns; }
void Pokemon::decrementThrash() { if (thrashTurns > 0) thrashTurns--; }

bool Pokemon::isConfused() const { return confusionTurns > 0; }
void Pokemon::setConfused(bool state, int turns) { confusionTurns = state ? turns : 0; }
void Pokemon::decrementConfusion() { if (confusionTurns > 0) confusionTurns--; }

bool Pokemon::isBiding() const { return bideTurns > 0; }
void Pokemon::startBide() { bideTurns = 2; bideDamageAmount = 0; }
void Pokemon::decrementBide() { if (bideTurns > 0) bideTurns--; }
int Pokemon::getBideTurns() const { return bideTurns; }
int Pokemon::getBideDamage() const { return bideDamageAmount; }
void Pokemon::clearBide() { bideTurns = 0; bideDamageAmount = 0; }

bool Pokemon::isTrapped() const { return trapTurns > 0; }
void Pokemon::startTrap(int turns) { trapTurns = turns; }
bool Pokemon::isSeeded() const { return seeded; }
void Pokemon::setSeed(bool state) { seeded = state; }
bool Pokemon::isDisabled() const { return disableTurns > 0; }
void Pokemon::applyDisable(int turns) { disableTurns = turns; }
bool Pokemon::hasSubstitute() const { return substituteHP > 0; }
void Pokemon::createSubstitute(int hp) { substituteHP = hp; }

void Pokemon::transformInto(const Pokemon& target) {
    type1 = target.getType1();
    type2 = target.getType2();
    attack = target.getAttack();
    defense = target.getDefense();
    specialStat = target.getSpecialStat();
    speed = target.getSpeed();
}

const Move* Pokemon::getLastUsedMove() const { return lastUsedMove; }

// Stat Stages
void Pokemon::applyStatChange(StatStage stat, int stages) {
    if (mistActive && stages < 0) {
        std::cout << name << "'s Mist prevents stat drops!\n";
        return;
    }
    statStages[stat] += stages;
}
void Pokemon::resetStatStages() { statStages.clear(); }
void Pokemon::setMist(bool state) { mistActive = state; }