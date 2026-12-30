#include "Agent.hpp"
#include "DamageCalculator.hpp"
#include <algorithm>
#include <array>
#include <limits>

namespace pokesim {

namespace {

uint8_t collectLegalSlots(const Pokemon& p, std::array<uint8_t, Pokemon::kMaxMoves>& out) noexcept {
    uint8_t count = 0;
    for (uint8_t i = 0; i < p.moveCount(); ++i) {
        if (p.canUseMoveSlot(i)) {
            out[count++] = i;
        }
    }
    return count;
}

double scoreMoveHeuristic(const Pokemon& self, const Pokemon& opp, const MoveSpec& spec) noexcept {
    if (spec.category != Category::STATUS) {
        double dmg = static_cast<double>(DamageCalculator::expectedDamage(self, opp, spec));
        if (dmg >= opp.currentHP()) {
            dmg += 1000.0; // Prioritize KO
        }
        if (spec.specialEffect == MoveEffect::DRAIN) {
            dmg *= 1.15;
        } else if (spec.specialEffect == MoveEffect::FAINT_USER && self.currentHP() > self.maxHP() / 3) {
            dmg *= 0.35; // Avoid premature self-KO unless low HP
        } else if (spec.specialEffect == MoveEffect::CHARGE_FIRST ||
                   spec.specialEffect == MoveEffect::TWO_TURN_FLY ||
                   spec.specialEffect == MoveEffect::TWO_TURN_DIG ||
                   spec.specialEffect == MoveEffect::RECHARGE_AFTER) {
            dmg *= 0.65; 
        }
        return dmg;
    }

    switch (spec.specialEffect) {
        case MoveEffect::HEAL_HALF:
        case MoveEffect::REST: {
            const double hpRatio = static_cast<double>(self.currentHP()) / static_cast<double>(self.maxHP());
            if (hpRatio < 0.45) {
                return static_cast<double>(self.maxHP()) * 0.45;
            }
            return 1.0;
        }
        case MoveEffect::APPLY_STATUS: {
            if (opp.status() == StatusCondition::NONE && !opp.hasSubstitute()) {
                if (spec.statusEffect == StatusCondition::SLEEP) return 42.0;
                if (spec.statusEffect == StatusCondition::PARALYSIS) return 30.0;
                return 22.0;
            }
            return 0.0;
        }
        case MoveEffect::STAT_CHANGE: {
            if (spec.statDelta > 0 && self.statStage(spec.statTarget) < 2 &&
                self.currentHP() > self.maxHP() / 2) {
                return 24.0 * spec.statDelta;
            }
            return 4.0;
        }
        case MoveEffect::LEECH_SEED:
            return (!opp.isSeeded() && opp.type1() != Type::GRASS && opp.type2() != Type::GRASS) ? 20.0 : 0.0;
        default:
            return 2.0;
    }
}

double evaluateState(const BattleState& state, uint8_t side, uint32_t turnsElapsed, uint32_t horizon) noexcept {
    const Pokemon& self = (side == 0) ? state.p1 : state.p2;
    const Pokemon& opp = (side == 0) ? state.p2 : state.p1;
    const double speedBonus = 0.04 * static_cast<double>(horizon - std::min(turnsElapsed, horizon));
    if (opp.isFainted() && !self.isFainted()) return +2.5 + speedBonus;
    if (self.isFainted() && !opp.isFainted()) return -2.5 - speedBonus;
    if (self.isFainted() && opp.isFainted()) return 0.0;

    const double selfHP = static_cast<double>(self.currentHP()) / static_cast<double>(self.maxHP());
    const double oppHP = static_cast<double>(opp.currentHP()) / static_cast<double>(opp.maxHP());
    double score = selfHP - oppHP;
    if (opp.status() == StatusCondition::SLEEP || opp.status() == StatusCondition::FREEZE) score += 0.25;
    if (opp.status() == StatusCondition::PARALYSIS || opp.status() == StatusCondition::BURN) score += 0.14;
    if (opp.status() == StatusCondition::POISON) score += 0.10;
    if (self.status() == StatusCondition::SLEEP || self.status() == StatusCondition::FREEZE) score -= 0.25;
    else if (self.status() != StatusCondition::NONE) score -= 0.12;
    if (opp.isSeeded()) score += 0.08;
    if (self.hasSubstitute()) score += 0.10;

    const int stageDiff =
        (self.statStage(StatStage::ATTACK) + self.statStage(StatStage::DEFENSE) +
         self.statStage(StatStage::SPECIAL) + self.statStage(StatStage::SPEED)) -
        (opp.statStage(StatStage::ATTACK) + opp.statStage(StatStage::DEFENSE) +
         opp.statStage(StatStage::SPECIAL) + opp.statStage(StatStage::SPEED));
    score += 0.03 * static_cast<double>(stageDiff);
    return score;
}

}

uint8_t RandomAgent::chooseMove(const BattleState& state, uint8_t side) {
    const Pokemon& self = (side == 0) ? state.p1 : state.p2;
    std::array<uint8_t, Pokemon::kMaxMoves> legal{};
    const uint8_t n = collectLegalSlots(self, legal);
    if (n == 0) {
        return kStruggleSlot;
    }
    return legal[static_cast<std::size_t>(rng_.nextInt(0, n - 1))];
}

uint8_t GreedyDamageAgent::chooseMove(const BattleState& state, uint8_t side) {
    const Pokemon& self = (side == 0) ? state.p1 : state.p2;
    const Pokemon& opp = (side == 0) ? state.p2 : state.p1;

    std::array<uint8_t, Pokemon::kMaxMoves> legal{};
    const uint8_t n = collectLegalSlots(self, legal);
    if (n == 0) {
        return kStruggleSlot;
    }

    uint8_t bestSlot = legal[0];
    double bestScore = -std::numeric_limits<double>::infinity();
    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t slot = legal[i];
        const double s = scoreMoveHeuristic(self, opp, self.moveAt(slot).spec());
        if (s > bestScore) {
            bestScore = s;
            bestSlot = slot;
        }
    }
    return bestSlot;
}

uint8_t MonteCarloSearchAgent::chooseMove(const BattleState& state, uint8_t side) {
    const Pokemon& self = (side == 0) ? state.p1 : state.p2;
    std::array<uint8_t, Pokemon::kMaxMoves> legal{};
    const uint8_t n = collectLegalSlots(self, legal);
    if (n == 0) {
        return kStruggleSlot;
    }
    if (n == 1) {
        return legal[0];
    }

    GreedyDamageAgent rolloutPolicy;
    const uint8_t oppSide = static_cast<uint8_t>(1U - side);


    constexpr uint32_t kMaxStackSeeds = 128;
    std::array<uint64_t, kMaxStackSeeds> sharedSeeds{};
    const uint32_t rollouts = std::min(rolloutsPerMove_, kMaxStackSeeds);
    for (uint32_t r = 0; r < rollouts; ++r) {
        sharedSeeds[r] = rng_.nextU64();
    }

    uint8_t bestSlot = legal[0];
    double bestAvgScore = -std::numeric_limits<double>::infinity();

    for (uint8_t i = 0; i < n; ++i) {
        const uint8_t candidateSlot = legal[i];
        double totalScore = 0.0;

        for (uint32_t r = 0; r < rollouts; ++r) {
            BattleState sim = state;
            sim.rng.reseed(sharedSeeds[r]);

            const uint8_t oppForced = BattleEngine::forcedMoveSlot(oppSide == 0 ? sim.p1 : sim.p2);
            const uint8_t oppMove = (oppForced == kFreeChoiceSlot)
                                        ? rolloutPolicy.chooseMove(sim, oppSide)
                                        : oppForced;
            if (side == 0) {
                BattleEngine::stepTurn(sim, candidateSlot, oppMove, nullptr);
            } else {
                BattleEngine::stepTurn(sim, oppMove, candidateSlot, nullptr);
            }

            uint32_t elapsed = 1;
            for (uint32_t depth = 1; depth < rolloutHorizon_ && !sim.isOver(); ++depth) {
                const uint8_t f1 = BattleEngine::forcedMoveSlot(sim.p1);
                const uint8_t f2 = BattleEngine::forcedMoveSlot(sim.p2);
                const uint8_t m1 = (f1 == kFreeChoiceSlot) ? rolloutPolicy.chooseMove(sim, 0) : f1;
                const uint8_t m2 = (f2 == kFreeChoiceSlot) ? rolloutPolicy.chooseMove(sim, 1) : f2;
                BattleEngine::stepTurn(sim, m1, m2, nullptr);
                ++elapsed;
            }

            totalScore += evaluateState(sim, side, elapsed, rolloutHorizon_);
        }

        const double avg = totalScore / static_cast<double>(rollouts);
        if (avg > bestAvgScore) {
            bestAvgScore = avg;
            bestSlot = candidateSlot;
        }
    }

    return bestSlot;
}

uint8_t CliAgent::chooseMove(const BattleState& state, uint8_t side) {
    const Pokemon& self = (side == 0) ? state.p1 : state.p2;
    if (!self.hasAnyUsableMove()) {
        out_ << self.name() << " has no usable moves left and uses Struggle!\n";
        return kStruggleSlot;
    }

    while (true) {
        out_ << "\nWhat will " << self.name() << " do? (HP: "
             << self.currentHP() << "/" << self.maxHP() << ")\n";
        for (uint8_t i = 0; i < self.moveCount(); ++i) {
            const Move& m = self.moveAt(i);
            out_ << "[" << (i + 1) << "] " << m.name()
                 << " (PP: " << m.pp() << "/" << m.maxPP() << ")";
            if (self.isDisabled() && self.disabledMoveSlot() == static_cast<int8_t>(i)) {
                out_ << " [DISABLED]";
            }
            out_ << "\n";
        }
        out_ << "> ";

        int choice = 0;
        if (!(in_ >> choice)) {
            if (in_.eof()) {
                for (uint8_t i = 0; i < self.moveCount(); ++i) {
                    if (self.canUseMoveSlot(i)) return i;
                }
                return kStruggleSlot;
            }
            in_.clear();
            in_.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            out_ << "Invalid input. Please enter a move number.\n";
            continue;
        }

        if (choice >= 1 && choice <= static_cast<int>(self.moveCount())) {
            const auto slot = static_cast<uint8_t>(choice - 1);
            if (self.canUseMoveSlot(slot)) {
                return slot;
            }
            out_ << "That move cannot be used right now (no PP or disabled)!\n";
        } else {
            out_ << "Choice out of range. Pick 1-" << static_cast<int>(self.moveCount()) << ".\n";
        }
    }
}

}
