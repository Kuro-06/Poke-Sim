#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "Types.hpp"
#include "Move.hpp"

class Pokemon {
public:
    Pokemon(std::string name, Type type1, Type type2, int maxHP, int attack, int defense, int specialStat, int speed);

    std::string getName() const;
    Type getType1() const;
    Type getType2() const;
    int getLevel() const;
    int getMaxHP() const;
    int getCurrentHP() const;
    int getAttack() const;
    int getDefense() const;
    int getSpecialStat() const;
    int getSpeed() const;

    std::vector<Move>& getMoves();
    void addMove(const Move& move);

    // HP Management
    void takeDamage(int amount);
    void heal(int amount);
    void fullHeal();
    void faint();
    bool isFainted() const;

    // Core Status
    StatusCondition getStatus() const;
    void setStatus(StatusCondition newStatus, int turns = 0);
    int getSleepTurns() const;
    void decrementSleepTurns();
    void applyEndOfTurnEffects();

    // State Machine Locks
    bool isRecharging() const;
    void setRecharging(bool state);
    bool isCharging() const;
    void setCharging(bool state, const Move* move = nullptr);
    const Move* getLockedMove() const;

    // Volatile Statuses
    bool isThrashing() const;
    void startThrash(const Move* move, int turns);
    void decrementThrash();
    
    bool isConfused() const;
    void setConfused(bool state, int turns = 0);
    void decrementConfusion();

    bool isBiding() const;
    void startBide();
    void decrementBide();
    int getBideTurns() const;
    int getBideDamage() const;
    void clearBide();

    bool isTrapped() const;
    void startTrap(int turns);
    bool isSeeded() const;
    void setSeed(bool state);
    bool isDisabled() const;
    void applyDisable(int turns);
    bool hasSubstitute() const;
    void createSubstitute(int hp);

    void transformInto(const Pokemon& target);
    const Move* getLastUsedMove() const;

    // Stat Stages
    void applyStatChange(StatStage stat, int stages);
    void resetStatStages();
    void setMist(bool state);

private:
    std::string name;
    Type type1, type2;
    int level, maxHP, currentHP;
    int attack, defense, specialStat, speed;
    StatusCondition status;
    int sleepTurns;

    bool rechargingState, chargingState;
    const Move* lockedMove;
    
    int thrashTurns = 0;
    int confusionTurns = 0;
    int bideTurns = 0;
    int bideDamageAmount = 0;
    int trapTurns = 0;
    int disableTurns = 0;
    int substituteHP = 0;
    bool seeded = false;
    bool mistActive = false;

    const Move* lastUsedMove = nullptr;
    std::unordered_map<StatStage, int> statStages;
    std::vector<Move> knownMoves;
};