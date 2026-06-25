#include "TypeChart.hpp"

double TypeChart::getEffectiveness(Type attackType, Type defenseType) {
    switch (attackType) {
        case Type::NORMAL:
            if (defenseType == Type::ROCK) return 0.5;
            if (defenseType == Type::GHOST) return 0.0;
            break;

        case Type::FIRE:
            if (defenseType == Type::BUG || defenseType == Type::GRASS || defenseType == Type::ICE) return 2.0;
            if (defenseType == Type::ROCK || defenseType == Type::FIRE || defenseType == Type::WATER || defenseType == Type::DRAGON) return 0.5;
            break;

        case Type::WATER:
            if (defenseType == Type::GROUND || defenseType == Type::ROCK || defenseType == Type::FIRE) return 2.0;
            if (defenseType == Type::WATER || defenseType == Type::GRASS || defenseType == Type::DRAGON) return 0.5;
            break;

        case Type::ELECTRIC:
            if (defenseType == Type::FLYING || defenseType == Type::WATER) return 2.0;
            if (defenseType == Type::GROUND) return 0.0;
            if (defenseType == Type::GRASS || defenseType == Type::ELECTRIC || defenseType == Type::DRAGON) return 0.5;
            break;

        case Type::GRASS:
            if (defenseType == Type::GROUND || defenseType == Type::ROCK || defenseType == Type::WATER) return 2.0;
            if (defenseType == Type::FLYING || defenseType == Type::POISON || defenseType == Type::BUG || 
                defenseType == Type::FIRE || defenseType == Type::GRASS || defenseType == Type::DRAGON) return 0.5;
            break;

        case Type::ICE:
            if (defenseType == Type::FLYING || defenseType == Type::GROUND || defenseType == Type::GRASS || defenseType == Type::DRAGON) return 2.0;
            if (defenseType == Type::WATER || defenseType == Type::ICE) return 0.5;
            break;

        case Type::FIGHTING:
            if (defenseType == Type::NORMAL || defenseType == Type::ROCK || defenseType == Type::ICE) return 2.0;
            if (defenseType == Type::FLYING || defenseType == Type::POISON || defenseType == Type::BUG || defenseType == Type::PSYCHIC) return 0.5;
            if (defenseType == Type::GHOST) return 0.0;
            break;

        case Type::POISON:
            if (defenseType == Type::GRASS || defenseType == Type::BUG) return 2.0; // Gen 1: Poison is SE against Bug!
            if (defenseType == Type::POISON || defenseType == Type::GROUND || defenseType == Type::ROCK || defenseType == Type::GHOST) return 0.5;
            break;

        case Type::GROUND:
            if (defenseType == Type::POISON || defenseType == Type::ROCK || defenseType == Type::FIRE || defenseType == Type::ELECTRIC) return 2.0;
            if (defenseType == Type::FLYING) return 0.0;
            if (defenseType == Type::BUG || defenseType == Type::GRASS) return 0.5;
            break;

        case Type::FLYING:
            if (defenseType == Type::FIGHTING || defenseType == Type::BUG || defenseType == Type::GRASS) return 2.0;
            if (defenseType == Type::ROCK || defenseType == Type::ELECTRIC) return 0.5;
            break;

        case Type::PSYCHIC:
            if (defenseType == Type::FIGHTING || defenseType == Type::POISON) return 2.0;
            if (defenseType == Type::PSYCHIC) return 0.5;
            break;

        case Type::BUG:
            if (defenseType == Type::GRASS || defenseType == Type::PSYCHIC || defenseType == Type::POISON) return 2.0; // Gen 1: Bug is SE against Poison!
            if (defenseType == Type::FIGHTING || defenseType == Type::FLYING || defenseType == Type::GHOST || defenseType == Type::FIRE) return 0.5;
            break;

        case Type::ROCK:
            if (defenseType == Type::FLYING || defenseType == Type::BUG || defenseType == Type::FIRE || defenseType == Type::ICE) return 2.0;
            if (defenseType == Type::FIGHTING || defenseType == Type::GROUND) return 0.5;
            break;

        case Type::GHOST:
            if (defenseType == Type::GHOST) return 2.0;
            if (defenseType == Type::NORMAL || defenseType == Type::PSYCHIC) return 0.0; // Gen 1 Glitch: Psychic is immune to Ghost!
            break;

        case Type::DRAGON:
            if (defenseType == Type::DRAGON) return 2.0;
            break;

        default:
            break;
    }

    return 1.0; // Default neutral multiplier
}