#pragma once

#include "BattleEngine.hpp"
#include "Rng.hpp"
#include <cstdint>
#include <iostream>

namespace pokesim {


class Agent {
public:
    virtual ~Agent() = default;
    virtual uint8_t chooseMove(const BattleState& state, uint8_t side) = 0;
};


class RandomAgent final : public Agent {
public:
    explicit RandomAgent(uint64_t seed = 1337) noexcept : rng_(seed) {}
    uint8_t chooseMove(const BattleState& state, uint8_t side) override;

private:
    BattleRng rng_;
};


class GreedyDamageAgent final : public Agent {
public:
    uint8_t chooseMove(const BattleState& state, uint8_t side) override;
};


class MonteCarloSearchAgent final : public Agent {
public:
    explicit MonteCarloSearchAgent(uint32_t rolloutsPerMove = 16,
                                   uint32_t rolloutHorizon = 8,
                                   uint64_t seed = 9001) noexcept
        : rolloutsPerMove_(rolloutsPerMove), rolloutHorizon_(rolloutHorizon), rng_(seed) {}

    uint8_t chooseMove(const BattleState& state, uint8_t side) override;

private:
    uint32_t rolloutsPerMove_;
    uint32_t rolloutHorizon_;
    BattleRng rng_;
};

class CliAgent final : public Agent {
public:
    explicit CliAgent(std::istream& in = std::cin, std::ostream& out = std::cout) noexcept
        : in_(in), out_(out) {}
    uint8_t chooseMove(const BattleState& state, uint8_t side) override;

private:
    std::istream& in_;
    std::ostream& out_;
};

}
