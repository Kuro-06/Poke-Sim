#pragma once
#include <string>

enum class Type { NORMAL, FIRE, WATER, GRASS, ELECTRIC, ICE, FIGHTING, POISON, GROUND, FLYING, PSYCHIC, BUG, ROCK, GHOST, DRAGON }; 

enum class Category { PHYSICAL, SPECIAL, STATUS };
enum class StatusCondition { NONE, POISON, BURN, PARALYSIS, SLEEP, FREEZE };
enum class MoveEffect { NONE, CHARGE_FIRST, RECHARGE_AFTER, RECOIL, HIGH_CRIT, MULTI_HIT, TRAP, THRASH_LOCK, FAINT_USER, BIDE, OHKO, FIXED_DAMAGE, DRAIN, DOUBLE_HIT, TWO_TURN_DIG, TWO_TURN_FLY };

enum class StatStage { ATTACK, DEFENSE, SPECIAL, SPEED, ACCURACY, EVASION, CRIT_RATE };


inline std::string statStageName(StatStage stat) {
    switch(stat) {
        case StatStage::ATTACK: return "Attack";
        case StatStage::DEFENSE: return "Defense";
        case StatStage::SPECIAL: return "Special";
        case StatStage::SPEED: return "Speed";
        case StatStage::ACCURACY: return "Accuracy";
        case StatStage::EVASION: return "Evasion";
        case StatStage::CRIT_RATE: return "Crit Rate";
        default: return "Stat";
    }
}