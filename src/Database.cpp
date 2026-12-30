#include "Database.hpp"
#include "Pokemon.hpp"
#include <stdexcept>
#include <string>

namespace pokesim {

Pokemon Pokedex::getSpecies(SpeciesId id, uint8_t level) noexcept {
    return Pokemon(id, level);
}

Pokemon Pokedex::getSpecies(std::string_view name, uint8_t level) {
    const auto id = findSpeciesByName(name);
    if (!id) {
        throw std::invalid_argument("Pokemon species not found in Pokedex: " + std::string(name));
    }
    return Pokemon(*id, level);
}

Move MoveDatabase::getMove(std::string_view name) {
    const auto id = findMoveByName(name);
    if (!id) {
        throw std::invalid_argument("Move not found in MoveDatabase: " + std::string(name));
    }
    return getMove(*id);
}

}
