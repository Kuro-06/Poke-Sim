#include "Pokemon.hpp"
#include <algorithm>

namespace pokesim {

namespace {

constexpr uint16_t calcGen1HP(uint16_t baseHP, uint8_t level) noexcept {
    return static_cast<uint16_t>(((2U * baseHP) * level) / 100U + level + 10U);
}

constexpr uint16_t calcGen1Stat(uint16_t baseStat, uint8_t level) noexcept {
    return static_cast<uint16_t>(((2U * baseStat) * level) / 100U + 5U);
}

}

Pokemon::Pokemon(SpeciesId id, uint8_t level) noexcept
    : speciesId_(id), level_(level < 1 ? 1 : (level > 100 ? 100 : level)) {
    const SpeciesSpec& spec = getSpeciesSpec(id);
    type1_ = spec.type1;
    type2_ = spec.type2;
    maxHP_ = calcGen1HP(spec.baseHP, level_);
    currentHP_ = maxHP_;
    attack_ = calcGen1Stat(spec.baseAttack, level_);
    defense_ = calcGen1Stat(spec.baseDefense, level_);
    specialStat_ = calcGen1Stat(spec.baseSpecial, level_);
    speed_ = calcGen1Stat(spec.baseSpeed, level_);
}

int Pokemon::applyStageMultiplier(int baseValue, int8_t stage) noexcept {
    const int s = std::clamp(static_cast<int>(stage), static_cast<int>(kMinStatStage), static_cast<int>(kMaxStatStage));
    int scaled = baseValue;
    if (s > 0) {
        scaled = (baseValue * (2 + s)) / 2;
    } else if (s < 0) {
        scaled = (baseValue * 2) / (2 - s);
    }
    return std::max(1, scaled);
}

int Pokemon::effectiveAttack(bool ignoreStages) const noexcept {
    int val = ignoreStages ? static_cast<int>(attack_)
                           : applyStageMultiplier(static_cast<int>(attack_), statStage(StatStage::ATTACK));
    if (status_ == StatusCondition::BURN) {
        val = std::max(1, val / 2);
    }
    return val;
}

int Pokemon::effectiveDefense(bool ignoreStages) const noexcept {
    return ignoreStages ? static_cast<int>(defense_)
                        : applyStageMultiplier(static_cast<int>(defense_), statStage(StatStage::DEFENSE));
}

int Pokemon::effectiveSpecial(bool ignoreStages) const noexcept {
    return ignoreStages ? static_cast<int>(specialStat_)
                        : applyStageMultiplier(static_cast<int>(specialStat_), statStage(StatStage::SPECIAL));
}

int Pokemon::effectiveSpeed(bool ignoreStages) const noexcept {
    int val = ignoreStages ? static_cast<int>(speed_)
                           : applyStageMultiplier(static_cast<int>(speed_), statStage(StatStage::SPEED));
    if (status_ == StatusCondition::PARALYSIS) {
        val = std::max(1, val / 4);
    }
    return val;
}

bool Pokemon::addMove(const Move& move) noexcept {
    if (moveCount_ >= kMaxMoves) {
        return false;
    }
    moves_[moveCount_++] = move;
    return true;
}

bool Pokemon::addMove(MoveId id) noexcept {
    return addMove(MoveDatabase::getMove(id));
}

bool Pokemon::canUseMoveSlot(uint8_t slot) const noexcept {
    if (slot >= moveCount_) {
        return false;
    }
    if (isDisabled() && static_cast<int8_t>(slot) == disabledMoveSlot_) {
        return false;
    }
    return moves_[slot].currentPP() > 0;
}

bool Pokemon::hasAnyUsableMove() const noexcept {
    for (uint8_t i = 0; i < moveCount_; ++i) {
        if (canUseMoveSlot(i)) {
            return true;
        }
    }
    return false;
}

DamageOutcome Pokemon::takeDamage(int amount, bool bypassSubstitute) noexcept {
    DamageOutcome out{};
    if (amount <= 0 || isFainted()) {
        return out;
    }

    if (!bypassSubstitute && substituteHP_ > 0) {
        out.hitSubstitute = true;
        const int absorbed = std::min(amount, static_cast<int>(substituteHP_));
        substituteHP_ = static_cast<uint16_t>(substituteHP_ - absorbed);
        out.hpLost = absorbed;
        if (substituteHP_ == 0) {
            out.substituteBroke = true;
        }
        return out;
    }

    const int dealt = std::min(amount, static_cast<int>(currentHP_));
    if (bideTurns_ > 0) {
        const uint32_t sum = static_cast<uint32_t>(bideDamage_) + static_cast<uint32_t>(dealt);
        bideDamage_ = static_cast<uint16_t>(std::min<uint32_t>(sum, 65535U));
    }
    currentHP_ = static_cast<uint16_t>(currentHP_ - dealt);
    out.hpLost = dealt;
    return out;
}

int Pokemon::heal(int amount) noexcept {
    if (amount <= 0 || isFainted()) {
        return 0;
    }
    const int missing = static_cast<int>(maxHP_) - static_cast<int>(currentHP_);
    const int healed = std::min(amount, missing);
    currentHP_ = static_cast<uint16_t>(currentHP_ + healed);
    return healed;
}

void Pokemon::fullHeal() noexcept {
    currentHP_ = maxHP_;
    clearStatus();
}

bool Pokemon::setStatus(StatusCondition newStatus, uint8_t turns, bool toxic) noexcept {
    if (newStatus == StatusCondition::NONE) {
        clearStatus();
        return true;
    }
    if (status_ != StatusCondition::NONE) {
        return false;
    }
    status_ = newStatus;
    sleepTurns_ = (newStatus == StatusCondition::SLEEP) ? turns : 0;
    badlyPoisoned_ = (newStatus == StatusCondition::POISON) && toxic;
    toxicCounter_ = 0;
    return true;
}

void Pokemon::clearStatus() noexcept {
    status_ = StatusCondition::NONE;
    sleepTurns_ = 0;
    badlyPoisoned_ = false;
    toxicCounter_ = 0;
}

int8_t Pokemon::statStage(StatStage stat) const noexcept {
    const auto idx = static_cast<std::size_t>(stat);
    return idx < kStatStageCount ? statStages_[idx] : 0;
}

int8_t Pokemon::applyStatChange(StatStage stat, int8_t delta, bool fromOpponent) noexcept {
    if (delta == 0) {
        return 0;
    }
    if (fromOpponent && mistActive_ && delta < 0) {
        return 0;
    }
    const auto idx = static_cast<std::size_t>(stat);
    if (idx >= kStatStageCount) {
        return 0;
    }
    const int prev = statStages_[idx];
    const int next = std::clamp(prev + static_cast<int>(delta),
                                static_cast<int>(kMinStatStage),
                                static_cast<int>(kMaxStatStage));
    statStages_[idx] = static_cast<int8_t>(next);
    return static_cast<int8_t>(next - prev);
}

void Pokemon::resetStatStages() noexcept {
    statStages_.fill(0);
}

void Pokemon::transformInto(const Pokemon& target) noexcept {
    type1_ = target.type1_;
    type2_ = target.type2_;
    attack_ = target.attack_;
    defense_ = target.defense_;
    specialStat_ = target.specialStat_;
    speed_ = target.speed_;
    statStages_ = target.statStages_;
    moveCount_ = target.moveCount_;
    for (uint8_t i = 0; i < moveCount_; ++i) {
        moves_[i] = Move(target.moves_[i].id(), 5);
    }
}

}
