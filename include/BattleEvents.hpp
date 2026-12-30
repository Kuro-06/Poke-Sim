#pragma once

#include "Database.hpp"
#include "Types.hpp"
#include <cstdint>
#include <iostream>
#include <vector>

namespace pokesim {

enum class EventType : uint8_t {
    BattleStart = 0,
    TurnStart,
    UsedMove,
    Charging,
    Recharging,
    FastAsleep,
    WokeUp,
    FrozenSolid,
    Thawed,
    FullyParalyzed,
    SnappedOutOfConfusion,
    HurtInConfusion,
    BideStart,
    BideStoring,
    BideUnleash,
    Missed,
    NoEffect,
    DamageDealt,
    SubstituteHit,
    SubstituteBroke,
    SubstituteCreated,
    Healed,
    RecoilDamage,
    StatusApplied,
    StatChanged,
    MistBlocked,
    HazeReset,
    EndOfTurnDamage,
    LeechSeedDrain,
    ConfusedFromFatigue,
    MoveDisabled,
    Transformed,
    MoveFailed,
    NothingHappened,
    Fainted,
    BattleEnd
};

struct BattleEvent {
    EventType type = EventType::TurnStart;
    uint8_t actorSide = 0; // 0 = P1, 1 = P2
    SpeciesId actorSpecies = SpeciesId::Bulbasaur;
    SpeciesId targetSpecies = SpeciesId::Bulbasaur;
    MoveId moveId = MoveId::Tackle;
    StatusCondition status = StatusCondition::NONE;
    StatStage stat = StatStage::ATTACK;
    int32_t value = 0;
    int32_t remainingHP = 0;
    int32_t maxHP = 0;
    float effectiveness = 1.0f;
    bool isCritical = false;
};

class EventSink {
public:
    virtual ~EventSink() = default;
    virtual void emit(const BattleEvent& event) = 0;
};

// In-memory event recorder
class VectorEventSink final : public EventSink {
public:
    void emit(const BattleEvent& event) override { events_.push_back(event); }
    const std::vector<BattleEvent>& events() const noexcept { return events_; }
    void clear() noexcept { events_.clear(); }

private:
    std::vector<BattleEvent> events_;
};

// Readable terminal renderer
class ConsoleEventSink final : public EventSink {
public:
    explicit ConsoleEventSink(std::ostream& out = std::cout) noexcept : out_(out) {}

    void emit(const BattleEvent& e) override {
        const auto actor = getSpeciesSpec(e.actorSpecies).name;
        const auto target = getSpeciesSpec(e.targetSpecies).name;
        const auto move = (static_cast<std::size_t>(e.moveId) < kMoveCount)
                              ? getMoveSpec(e.moveId).name
                              : std::string_view("Struggle");

        switch (e.type) {
            case EventType::BattleStart:
                out_ << "\n=== BATTLE START ===\n" << actor << " vs " << target << "!\n";
                break;
            case EventType::TurnStart:
                out_ << "\n--- Turn " << e.value << " ---\n";
                break;
            case EventType::UsedMove:
                out_ << actor << " used " << move << "!\n";
                break;
            case EventType::Charging:
                out_ << actor << " is charging " << move << "!\n";
                break;
            case EventType::Recharging:
                out_ << actor << " must recharge!\n";
                break;
            case EventType::FastAsleep:
                out_ << actor << " is fast asleep!\n";
                break;
            case EventType::WokeUp:
                out_ << actor << " woke up!\n";
                break;
            case EventType::FrozenSolid:
                out_ << actor << " is frozen solid!\n";
                break;
            case EventType::Thawed:
                out_ << target << " thawed out!\n";
                break;
            case EventType::FullyParalyzed:
                out_ << actor << " is fully paralyzed!\n";
                break;
            case EventType::SnappedOutOfConfusion:
                out_ << actor << " snapped out of confusion!\n";
                break;
            case EventType::HurtInConfusion:
                out_ << actor << " hurt itself in confusion for " << e.value
                     << " damage! (HP: " << e.remainingHP << "/" << e.maxHP << ")\n";
                break;
            case EventType::BideStart:
                out_ << actor << " is biding its time!\n";
                break;
            case EventType::BideStoring:
                out_ << actor << " is storing energy!\n";
                break;
            case EventType::BideUnleash:
                out_ << actor << " unleashed energy for " << e.value << " damage!\n";
                break;
            case EventType::Missed:
                out_ << actor << "'s attack missed!\n";
                break;
            case EventType::NoEffect:
                out_ << "It doesn't affect " << target << "...\n";
                break;
            case EventType::DamageDealt:
                if (e.isCritical) out_ << "A critical hit!\n";
                if (e.effectiveness > 1.0f) out_ << "It's super effective!\n";
                else if (e.effectiveness < 1.0f) out_ << "It's not very effective...\n";
                out_ << target << " took " << e.value << " damage! (HP: "
                     << e.remainingHP << "/" << e.maxHP << ")\n";
                break;
            case EventType::SubstituteHit:
                out_ << target << "'s substitute absorbed " << e.value << " damage!\n";
                break;
            case EventType::SubstituteBroke:
                out_ << target << "'s substitute broke!\n";
                break;
            case EventType::SubstituteCreated:
                out_ << actor << " put up a substitute (" << e.value << " HP)!\n";
                break;
            case EventType::Healed:
                out_ << actor << " restored " << e.value << " HP! (HP: "
                     << e.remainingHP << "/" << e.maxHP << ")\n";
                break;
            case EventType::RecoilDamage:
                out_ << actor << " took " << e.value << " recoil damage! (HP: "
                     << e.remainingHP << "/" << e.maxHP << ")\n";
                break;
            case EventType::StatusApplied:
                out_ << target << " became " << statusName(e.status) << "!\n";
                break;
            case EventType::StatChanged:
                out_ << target << "'s " << statStageName(e.stat)
                     << (e.value > 0 ? " rose" : " fell")
                     << ((e.value >= 2 || e.value <= -2) ? " sharply!\n" : "!\n");
                break;
            case EventType::MistBlocked:
                out_ << target << "'s Mist prevented stat drops!\n";
                break;
            case EventType::HazeReset:
                out_ << "All stat changes and volatile effects were eliminated!\n";
                break;
            case EventType::EndOfTurnDamage:
                out_ << actor << " took " << e.value << " end-of-turn damage! (HP: "
                     << e.remainingHP << "/" << e.maxHP << ")\n";
                break;
            case EventType::LeechSeedDrain:
                out_ << actor << " had " << e.value << " HP sapped by Leech Seed!\n";
                break;
            case EventType::ConfusedFromFatigue:
                out_ << actor << " became confused due to fatigue!\n";
                break;
            case EventType::MoveDisabled:
                out_ << target << "'s " << move << " was disabled!\n";
                break;
            case EventType::Transformed:
                out_ << actor << " transformed into " << target << "!\n";
                break;
            case EventType::MoveFailed:
                out_ << "But it failed!\n";
                break;
            case EventType::NothingHappened:
                out_ << "But nothing happened!\n";
                break;
            case EventType::Fainted:
                out_ << target << " fainted!\n";
                break;
            case EventType::BattleEnd:
                out_ << "\n=== BATTLE OVER ===\n";
                if (e.value >= 0) {
                    out_ << actor << " wins in " << e.remainingHP << " turns!\n";
                } else {
                    out_ << "Battle reached turn limit (draw).\n";
                }
                break;
        }
    }

private:
    std::ostream& out_;
};

} 
