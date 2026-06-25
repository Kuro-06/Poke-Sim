#pragma once
#include "Pokemon.hpp"
#include "Move.hpp"
#include <string>

class Pokedex {
public:

    static Pokemon getSpecies(const std::string& name);
};

class MoveDatabase {
public:

    static Move getMove(const std::string& name);
};