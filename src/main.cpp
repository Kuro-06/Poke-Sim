#include "Agent.hpp"
#include "BattleEngine.hpp"
#include "BattleEvents.hpp"
#include "Database.hpp"
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace {

void assignDefaultMoves(pokesim::Pokemon& p) {
    using namespace pokesim;
    if (p.speciesId() == SpeciesId::Charizard) {
        p.addMove(MoveId::Flamethrower);
        p.addMove(MoveId::Fly);
        p.addMove(MoveId::Slash);
        p.addMove(MoveId::FireSpin);
    } else if (p.speciesId() == SpeciesId::Mewtwo) {
        p.addMove(MoveId::Psychic);
        p.addMove(MoveId::Amnesia);
        p.addMove(MoveId::Recover);
        p.addMove(MoveId::ThunderWave);
    } else {
        for (const auto& m : kMoveTable) {
            if (p.moveCount() >= 2) break;
            if (m.category != Category::STATUS && m.power >= 60 && m.power <= 110 &&
                (m.type == p.type1() || m.type == p.type2())) {
                p.addMove(m.id);
            }
        }
        if (p.moveCount() < 4) p.addMove(MoveId::BodySlam);
        if (p.moveCount() < 4) p.addMove(MoveId::HyperBeam);
        if (p.moveCount() < 4) p.addMove(MoveId::ThunderWave);
        if (p.moveCount() < 4) p.addMove(MoveId::Slash);
    }
}

void printUsage() {
    std::cout
        << "PokeSim — Gen 1 Combat Simulation\n"
        << "Usage: PokeSim [options]\n"
        << "  --p1 <Species>              Player 1 species (default: Charizard)\n"
        << "  --p2 <Species>              Player 2 species (default: Mewtwo)\n"
        << "  --ai <pvp|random|greedy|search>  Player 2 controller (default: search)\n"
        << "  --auto                      Run AI vs AI (Greedy vs --ai)\n"
        << "  --seed <uint64>             Deterministic RNG seed (default: 42)\n"
        << "  --list-species              Print all 151 species and exit\n"
        << "  --list-moves                Print all 163 moves and exit\n"
        << "  --help                      Show this help message\n";
}

}

int main(int argc, char* argv[]) {
    using namespace pokesim;

    std::string p1Name = "Charizard";
    std::string p2Name = "Mewtwo";
    std::string aiMode = "search";
    bool autoPlay = false;
    uint64_t seed = 42;

    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--help" || arg == "-h") {
            printUsage();
            return 0;
        }
        if (arg == "--list-species") {
            for (const auto& s : kSpeciesTable) {
                std::cout << static_cast<int>(s.id) + 1 << ". " << s.name << " ("
                          << typeName(s.type1);
                if (s.type2 != Type::NONE) std::cout << "/" << typeName(s.type2);
                std::cout << ")\n";
            }
            return 0;
        }
        if (arg == "--list-moves") {
            for (const auto& m : kMoveTable) {
                std::cout << m.name << " [" << typeName(m.type) << ", Pow " << m.power
                          << ", Acc " << static_cast<int>(m.accuracy) << "]\n";
            }
            return 0;
        }
        if (arg == "--auto") {
            autoPlay = true;
        } else if (arg == "--p1" && i + 1 < argc) {
            p1Name = argv[++i];
        } else if (arg == "--p2" && i + 1 < argc) {
            p2Name = argv[++i];
        } else if (arg == "--ai" && i + 1 < argc) {
            aiMode = argv[++i];
        } else if (arg == "--seed" && i + 1 < argc) {
            try {
                seed = std::stoull(argv[++i]);
            } catch (const std::exception&) {
                std::cerr << "Invalid --seed value.\n";
                return 1;
            }
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            printUsage();
            return 1;
        }
    }

    try {
        Pokemon player1 = Pokedex::getSpecies(p1Name);
        Pokemon player2 = Pokedex::getSpecies(p2Name);
        assignDefaultMoves(player1);
        assignDefaultMoves(player2);

        std::unique_ptr<Agent> agent1 =
            autoPlay ? std::unique_ptr<Agent>(std::make_unique<GreedyDamageAgent>())
                     : std::unique_ptr<Agent>(std::make_unique<CliAgent>());

        std::unique_ptr<Agent> agent2;
        if (aiMode == "pvp") {
            agent2 = std::make_unique<CliAgent>();
        } else if (aiMode == "random") {
            agent2 = std::make_unique<RandomAgent>(seed + 1);
        } else if (aiMode == "greedy") {
            agent2 = std::make_unique<GreedyDamageAgent>();
        } else if (aiMode == "search") {
            agent2 = std::make_unique<MonteCarloSearchAgent>(24, 8, seed + 2);
        } else {
            std::cerr << "Unknown --ai mode: " << aiMode << "\n";
            return 1;
        }

        BattleState state(player1, player2, seed);
        ConsoleEventSink console;
        BattleEngine::runBattle(state, *agent1, *agent2, &console);
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
