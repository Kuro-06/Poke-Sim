#include "Move.hpp"
#include <utility>

Move::Move(std::string name, Type type, Category category, int power, int accuracy, 
           int pp, int priority, StatusCondition effect, int effectChance, MoveEffect specialEffect)
    : name(std::move(name)), type(type), category(category), power(power), accuracy(accuracy), 
      maxPP(pp), currentPP(pp), priority(priority), effect(effect), 
      effectChance(effectChance), specialEffect(specialEffect) {}

bool Move::usePP() {
    if (currentPP > 0) { 
        currentPP--; 
        return true; 
    }
    return false;
}

std::string Move::getName() const { return name; }
Type Move::getType() const { return type; }
Category Move::getCategory() const { return category; }
int Move::getPower() const { return power; }
int Move::getAccuracy() const { return accuracy; }
int Move::getPP() const { return currentPP; }
int Move::getPriority() const { return priority; }
StatusCondition Move::getEffect() const { return effect; }
int Move::getEffectChance() const { return effectChance; }
MoveEffect Move::getSpecialEffect() const { return specialEffect; }