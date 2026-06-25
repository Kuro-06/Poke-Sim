#pragma once
#include <string>
#include "Types.hpp"

class Move {
public:
    Move(std::string name, Type type, Category category, int power, int accuracy, 
         int pp, int priority, StatusCondition effect = StatusCondition::NONE, 
         int effectChance = 0, MoveEffect specialEffect = MoveEffect::NONE);

    bool usePP();

    // Getters
    std::string getName() const;
    Type getType() const;
    Category getCategory() const;
    int getPower() const;
    int getAccuracy() const;
    int getPP() const;
    int getPriority() const;
    StatusCondition getEffect() const;
    int getEffectChance() const;
    MoveEffect getSpecialEffect() const;

private:
    std::string name;
    Type type;
    Category category;
    int power;
    int accuracy;
    int maxPP;
    int currentPP;
    int priority;
    StatusCondition effect;
    int effectChance;
    MoveEffect specialEffect;
};