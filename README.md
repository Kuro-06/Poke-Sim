# Pokémon Generation 1 Battle Engine

A high-fidelity, terminal-based combat simulator replicating the mechanics, mathematics, and edge cases of the 1996 Generation 1 Pokémon games. This project serves as a proof-of-concept for advanced Object-Oriented Programming (OOP) and modern C++ design patterns, modeling a complex, state-driven ecosystem with strict memory management.

## Technical Architecture

* **The Registry Pattern ($O(1)$ Lookups):** Game data (all 151 Pokémon and moves) is decoupled from the game engine. Data is stored in statically initialized `std::unordered_map` dictionaries, ensuring memory is allocated exactly once at runtime for optimal performance.
* **Internal State Machines:** The `Pokemon` entity class tracks internal lock states (`isCharging`, `isBiding`, `isThrashing`). The `BattleEngine` reads these states to dynamically bypass standard control loops and process multi-turn mechanics.
* **Pointer & Reference Semantics:** Demonstrates memory-efficient execution. Turn orders use pointers to dynamically resolve speed-ties and priority brackets without creating expensive object copies. Moves are passed by reference for direct resource mutation.
* **Encapsulation:** Entity data (HP, status, stat stages) is strictly private. State is mutated only through controlled public methods to guarantee valid execution states and prevent health from dropping below zero.

## Algorithmic Accuracy

The engine accurately recreates the original Game Boy algorithms, including the exact Generation 1 damage formula:

$$ \text{Damage} = \left( \frac{\left( \frac{2 \times \text{Level} \times \text{Crit}}{5} + 2 \right) \times \text{Power} \times \frac{\text{Attack}}{\text{Defense}}}{50} + 2 \right) \times \text{STAB} \times \text{Type} \times \text{RNG} $$

**Replicated Mechanics:**

* **Era-Accurate Type Chart:** Hardcoded to reflect the 1996 programming logic (e.g., Psychic's complete immunity to Ghost-type attacks, Bug/Poison mutual weakness).
* **Complex Move Logic:** Full support for recoil, multi-hit algorithms, health draining, fixed damage, one-hit KOs, and trapping fields.
* **Stat & Status Engine:** Tracks combat stages (-6 to +6) and processes volatile conditions (Confusion, Leech Seed, Substitute, Disable).

## Implementation Example

Because data and logic are decoupled, constructing complex combat scenarios requires minimal configuration:

```cpp
#include "Pokemon.hpp"
#include "BattleEngine.hpp"
#include "Database.hpp"

int main() {
    // 1. Fetch O(1) templates from the static Registry
    Pokemon player1 = Pokedex::getSpecies("Charizard");
    Pokemon player2 = Pokedex::getSpecies("Mewtwo");

    // 2. Attach modular Move blueprints
    player1.addMove(MoveDatabase::getMove("Fire Spin"));    // Multi-turn trap
    player1.addMove(MoveDatabase::getMove("Double-Edge"));  // Recoil physics
    
    player2.addMove(MoveDatabase::getMove("Amnesia"));      // +2 Special stat modifier
    player2.addMove(MoveDatabase::getMove("Recover"));      // 50% max HP restoration

    // 3. Pass by reference to the Engine
    BattleEngine engine;
    engine.startBattle(player1, player2);

    return 0;
}

```

## Build & Run

This project utilizes CMake for cross-platform building.

**1. Generate the Build Environment:**

```bash
cmake -S . -B build

```

**2. Compile the Executable:**

```bash
cmake --build build

```

**3. Execute the Simulator:**

* **Linux/macOS:** `./build/PokemonBattle`
* **Windows:** `.\build\Debug\PokemonBattle.exe`

## Future Development

* **Party Roster System:** Expanding the 1v1 architecture into a 6v6 party array, incorporating priority +6 switching mechanics.
* **AI Controller:** Building a polymorphic `Player` interface to enable CPU-driven decision-making alongside terminal inputs.