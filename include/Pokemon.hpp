#pragma once

#include "Database.hpp"
#include "Move.hpp"
#include "Types.hpp"
#include <array>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace pokesim {

struct DamageOutcome {
    int hpLost = 0;
    bool hitSubstitute = false;
    bool substituteBroke = false;
};

class Pokemon {
public:
    static constexpr uint8_t kMaxMoves = 4;
    static constexpr int8_t kMinStatStage = -6;
    static constexpr int8_t kMaxStatStage = +6;

    Pokemon() noexcept = default;
    explicit Pokemon(SpeciesId id, uint8_t level = 50) noexcept;

    // Immutable species blueprint lookup (O(1) into kSpeciesTable)
    constexpr SpeciesId speciesId() const noexcept { return speciesId_; }
    const SpeciesSpec& speciesSpec() const noexcept { return getSpeciesSpec(speciesId_); }
    std::string_view name() const noexcept { return speciesSpec().name; }


    constexpr Type type1() const noexcept { return type1_; }
    constexpr Type type2() const noexcept { return type2_; }
    void setTypes(Type t1, Type t2) noexcept { type1_ = t1; type2_ = t2; }

    // Level & HP
    constexpr uint8_t level() const noexcept { return level_; }
    constexpr int maxHP() const noexcept { return maxHP_; }
    constexpr int currentHP() const noexcept { return currentHP_; }
    constexpr bool isFainted() const noexcept { return currentHP_ == 0; }

    // Base computed stats 
    constexpr int baseAttack() const noexcept { return attack_; }
    constexpr int baseDefense() const noexcept { return defense_; }
    constexpr int baseSpecial() const noexcept { return specialStat_; }
    constexpr int baseSpeed() const noexcept { return speed_; }

    // Effective battle stats
    int effectiveAttack(bool ignoreStages = false) const noexcept;
    int effectiveDefense(bool ignoreStages = false) const noexcept;
    int effectiveSpecial(bool ignoreStages = false) const noexcept;
    int effectiveSpeed(bool ignoreStages = false) const noexcept;

    // Moves 
    bool addMove(const Move& move) noexcept;
    bool addMove(MoveId id) noexcept;
    constexpr uint8_t moveCount() const noexcept { return moveCount_; }
    Move& moveAt(uint8_t slot) noexcept { return moves_[slot]; }
    const Move& moveAt(uint8_t slot) const noexcept { return moves_[slot]; }
    bool canUseMoveSlot(uint8_t slot) const noexcept;
    bool hasAnyUsableMove() const noexcept;

    // HP management
    DamageOutcome takeDamage(int amount, bool bypassSubstitute = false) noexcept;
    int heal(int amount) noexcept;
    void fullHeal() noexcept;
    void faint() noexcept { currentHP_ = 0; }

    // Non-volatile status
    constexpr StatusCondition status() const noexcept { return status_; }
    bool setStatus(StatusCondition newStatus, uint8_t sleepTurns = 0, bool toxic = false) noexcept;
    void clearStatus() noexcept;
    constexpr uint8_t sleepTurns() const noexcept { return sleepTurns_; }
    void decrementSleepTurns() noexcept { if (sleepTurns_ > 0) --sleepTurns_; }
    constexpr bool isBadlyPoisoned() const noexcept { return badlyPoisoned_; }
    constexpr uint8_t toxicCounter() const noexcept { return toxicCounter_; }
    uint8_t incrementToxicCounter() noexcept {
        if (toxicCounter_ < 15) ++toxicCounter_;
        return toxicCounter_;
    }

    // Multi-turn state machine locks
    constexpr bool isRecharging() const noexcept { return recharging_; }
    void setRecharging(bool state) noexcept { recharging_ = state; }

    constexpr bool isCharging() const noexcept { return charging_; }
    constexpr bool isSemiInvulnerable() const noexcept { return semiInvulnerable_; }
    void startCharge(int8_t slot, bool semiInvulnerable) noexcept {
        charging_ = true;
        semiInvulnerable_ = semiInvulnerable;
        lockedMoveSlot_ = slot;
    }
    void clearCharge() noexcept {
        charging_ = false;
        semiInvulnerable_ = false;
        if (thrashTurns_ == 0 && bideTurns_ == 0) {
            lockedMoveSlot_ = -1;
        }
    }

    constexpr int8_t lockedMoveSlot() const noexcept { return lockedMoveSlot_; }

    constexpr bool isThrashing() const noexcept { return thrashTurns_ > 0; }
    void startThrash(int8_t slot, uint8_t turns) noexcept {
        lockedMoveSlot_ = slot;
        thrashTurns_ = turns;
    }
    void decrementThrash() noexcept {
        if (thrashTurns_ > 0) {
            --thrashTurns_;
            if (thrashTurns_ == 0 && !charging_ && bideTurns_ == 0) {
                lockedMoveSlot_ = -1;
            }
        }
    }

    constexpr bool isBiding() const noexcept { return bideTurns_ > 0; }
    void startBide(int8_t slot, uint8_t turns = 2) noexcept {
        lockedMoveSlot_ = slot;
        bideTurns_ = turns;
        bideDamage_ = 0;
    }
    void decrementBide() noexcept { if (bideTurns_ > 0) --bideTurns_; }
    constexpr uint8_t bideTurns() const noexcept { return bideTurns_; }
    constexpr uint16_t bideDamage() const noexcept { return bideDamage_; }
    void clearBide() noexcept {
        bideTurns_ = 0;
        bideDamage_ = 0;
        if (!charging_ && thrashTurns_ == 0) {
            lockedMoveSlot_ = -1;
        }
    }

    // Volatile statuses
    constexpr bool isConfused() const noexcept { return confusionTurns_ > 0; }
    void setConfused(uint8_t turns) noexcept { confusionTurns_ = turns; }
    void clearConfusion() noexcept { confusionTurns_ = 0; }
    void decrementConfusion() noexcept { if (confusionTurns_ > 0) --confusionTurns_; }

    constexpr bool isTrapped() const noexcept { return trapTurns_ > 0; }
    void startTrap(uint8_t turns) noexcept { trapTurns_ = turns; }
    void decrementTrap() noexcept { if (trapTurns_ > 0) --trapTurns_; }

    constexpr bool isSeeded() const noexcept { return seeded_; }
    void setSeeded(bool state) noexcept { seeded_ = state; }

    constexpr bool isDisabled() const noexcept { return disableTurns_ > 0 && disabledMoveSlot_ >= 0; }
    constexpr int8_t disabledMoveSlot() const noexcept { return disabledMoveSlot_; }
    void applyDisable(int8_t slot, uint8_t turns) noexcept {
        disabledMoveSlot_ = slot;
        disableTurns_ = turns;
    }
    void decrementDisable() noexcept {
        if (disableTurns_ > 0) {
            --disableTurns_;
            if (disableTurns_ == 0) {
                disabledMoveSlot_ = -1;
            }
        }
    }

    constexpr bool hasSubstitute() const noexcept { return substituteHP_ > 0; }
    constexpr uint16_t substituteHP() const noexcept { return substituteHP_; }
    void createSubstitute(uint16_t hp) noexcept { substituteHP_ = hp; }

    constexpr bool isRaging() const noexcept { return raging_; }
    void setRaging(bool state) noexcept { raging_ = state; }

    constexpr MoveId lastUsedMove() const noexcept { return lastUsedMove_; }
    void setLastUsedMove(MoveId id) noexcept { lastUsedMove_ = id; }

    constexpr uint16_t lastPhysicalDamageTaken() const noexcept { return lastPhysicalDamageTaken_; }
    void setLastPhysicalDamageTaken(uint16_t dmg) noexcept { lastPhysicalDamageTaken_ = dmg; }
    void clearTurnDamageTracking() noexcept { lastPhysicalDamageTaken_ = 0; }

    // Stat stages
    int8_t statStage(StatStage stat) const noexcept;
    int8_t applyStatChange(StatStage stat, int8_t delta, bool fromOpponent = false) noexcept;
    void resetStatStages() noexcept;
    constexpr bool mistActive() const noexcept { return mistActive_; }
    void setMist(bool state) noexcept { mistActive_ = state; }

    void transformInto(const Pokemon& target) noexcept;

    static int applyStageMultiplier(int baseValue, int8_t stage) noexcept;

private:
    SpeciesId speciesId_ = SpeciesId::Bulbasaur;
    Type type1_ = Type::NORMAL;
    Type type2_ = Type::NONE;
    uint8_t level_ = 50;

    uint16_t maxHP_ = 1;
    uint16_t currentHP_ = 1;
    uint16_t attack_ = 1;
    uint16_t defense_ = 1;
    uint16_t specialStat_ = 1;
    uint16_t speed_ = 1;

    std::array<Move, kMaxMoves> moves_{};
    uint8_t moveCount_ = 0;

    std::array<int8_t, kStatStageCount> statStages_{};

    StatusCondition status_ = StatusCondition::NONE;
    uint8_t sleepTurns_ = 0;
    uint8_t toxicCounter_ = 0;

    int8_t lockedMoveSlot_ = -1;
    int8_t disabledMoveSlot_ = -1;
    MoveId lastUsedMove_ = MoveId::Count;

    uint8_t thrashTurns_ = 0;
    uint8_t confusionTurns_ = 0;
    uint8_t bideTurns_ = 0;
    uint8_t trapTurns_ = 0;
    uint8_t disableTurns_ = 0;

    uint16_t bideDamage_ = 0;
    uint16_t substituteHP_ = 0;
    uint16_t lastPhysicalDamageTaken_ = 0;

    bool recharging_ = false;
    bool charging_ = false;
    bool semiInvulnerable_ = false;
    bool seeded_ = false;
    bool mistActive_ = false;
    bool badlyPoisoned_ = false;
    bool raging_ = false;
};

static_assert(std::is_trivially_copyable_v<Pokemon>, "Pokemon must be trivially copyable for fast state cloning");
static_assert(sizeof(Pokemon) <= 96, "Pokemon combatant state must stay compact (<= 96 bytes)");

}
