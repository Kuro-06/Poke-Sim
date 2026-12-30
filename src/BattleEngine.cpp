#include "BattleEngine.hpp"
#include "Agent.hpp"
#include "DamageCalculator.hpp"
#include "TypeChart.hpp"
#include <algorithm>
#include <cstring>

namespace pokesim {

namespace {

inline void emitEvent(EventSink* sink, const BattleEvent& ev) noexcept {
    if (sink != nullptr) {
        sink->emit(ev);
    }
}

inline int rollGen1MultiHitCount(BattleRng& rng) noexcept {
    const int r = rng.nextInt(1, 8);
    if (r <= 3) return 2;
    if (r <= 6) return 3;
    if (r == 7) return 4;
    return 5;
}

inline int effectiveMoveAccuracy(const Pokemon& attacker,
                                 const Pokemon& defender,
                                 const MoveSpec& spec) noexcept {
    if (spec.accuracy == 0) {
        return 100;
    }
    const int netStage = std::clamp(
        static_cast<int>(attacker.statStage(StatStage::ACCURACY)) -
            static_cast<int>(defender.statStage(StatStage::EVASION)),
        static_cast<int>(Pokemon::kMinStatStage),
        static_cast<int>(Pokemon::kMaxStatStage));
    const int scaled = Pokemon::applyStageMultiplier(static_cast<int>(spec.accuracy),
                                                     static_cast<int8_t>(netStage));
    return std::clamp(scaled, 1, 100);
}

inline bool targetsDefender(const MoveSpec& spec) noexcept {
    if (spec.category != Category::STATUS) {
        return true;
    }
    switch (spec.specialEffect) {
        case MoveEffect::APPLY_STATUS:
        case MoveEffect::LEECH_SEED:
        case MoveEffect::CONFUSE_TARGET:
        case MoveEffect::DISABLE:
            return true;
        case MoveEffect::STAT_CHANGE:
            return spec.statDelta < 0;
        default:
            return false;
    }
}

inline const MoveSpec& slotMoveSpec(const Pokemon& p, uint8_t slot) noexcept {
    if (slot == kStruggleSlot || slot >= p.moveCount()) {
        return getMoveSpec(MoveId::Struggle);
    }
    return p.moveAt(slot).spec();
}

inline void clearActiveLocks(Pokemon& p) noexcept {
    p.clearCharge();
    if (p.isThrashing()) {
        while (p.isThrashing()) {
            p.decrementThrash();
        }
    }
    if (p.isBiding()) {
        p.clearBide();
    }
}

inline void applyDamageWithEvents(Pokemon& attacker,
                                  Pokemon& defender,
                                  uint8_t actorSide,
                                  const MoveSpec& spec,
                                  int rawDamage,
                                  float effectiveness,
                                  bool isCritical,
                                  bool bypassSubstitute,
                                  EventSink* sink,
                                  DamageOutcome& outOutcome) noexcept {
    outOutcome = defender.takeDamage(rawDamage, bypassSubstitute);
    if (outOutcome.hitSubstitute) {
        BattleEvent subEv{};
        subEv.type = EventType::SubstituteHit;
        subEv.actorSide = actorSide;
        subEv.actorSpecies = attacker.speciesId();
        subEv.targetSpecies = defender.speciesId();
        subEv.moveId = spec.id;
        subEv.value = outOutcome.hpLost;
        emitEvent(sink, subEv);
        if (outOutcome.substituteBroke) {
            BattleEvent brokeEv = subEv;
            brokeEv.type = EventType::SubstituteBroke;
            emitEvent(sink, brokeEv);
        }
        return;
    }

    if (spec.category == Category::PHYSICAL && outOutcome.hpLost > 0) {
        defender.setLastPhysicalDamageTaken(static_cast<uint16_t>(outOutcome.hpLost));
    }

    BattleEvent dmgEv{};
    dmgEv.type = EventType::DamageDealt;
    dmgEv.actorSide = actorSide;
    dmgEv.actorSpecies = attacker.speciesId();
    dmgEv.targetSpecies = defender.speciesId();
    dmgEv.moveId = spec.id;
    dmgEv.value = outOutcome.hpLost;
    dmgEv.remainingHP = defender.currentHP();
    dmgEv.maxHP = defender.maxHP();
    dmgEv.effectiveness = effectiveness;
    dmgEv.isCritical = isCritical;
    emitEvent(sink, dmgEv);

    if (spec.type == Type::FIRE && defender.status() == StatusCondition::FREEZE &&
        !defender.isFainted()) {
        defender.clearStatus();
        BattleEvent thawEv = dmgEv;
        thawEv.type = EventType::Thawed;
        emitEvent(sink, thawEv);
    }

    if (defender.isRaging() && outOutcome.hpLost > 0 && !defender.isFainted()) {
        const int8_t delta = defender.applyStatChange(StatStage::ATTACK, +1, false);
        if (delta != 0) {
            BattleEvent statEv{};
            statEv.type = EventType::StatChanged;
            statEv.actorSide = static_cast<uint8_t>(1U - actorSide);
            statEv.actorSpecies = defender.speciesId();
            statEv.targetSpecies = defender.speciesId();
            statEv.stat = StatStage::ATTACK;
            statEv.value = delta;
            emitEvent(sink, statEv);
        }
    }

    if (defender.isFainted()) {
        BattleEvent faintEv{};
        faintEv.type = EventType::Fainted;
        faintEv.actorSide = actorSide;
        faintEv.actorSpecies = attacker.speciesId();
        faintEv.targetSpecies = defender.speciesId();
        emitEvent(sink, faintEv);
    }
}

}

uint64_t BattleState::stateHash() const noexcept {

    uint64_t h = 14695981039346656037ULL;
    auto mix = [&](uint64_t v) noexcept {
        h ^= v;
        h *= 1099511628211ULL;
    };
    auto mixPokemon = [&](const Pokemon& p) noexcept {
        mix(static_cast<uint64_t>(p.speciesId()));
        mix(static_cast<uint64_t>(p.currentHP()));
        mix(static_cast<uint64_t>(p.maxHP()));
        mix(static_cast<uint64_t>(p.status()));
        mix(static_cast<uint64_t>(p.sleepTurns()));
        mix(static_cast<uint64_t>(p.type1()));
        mix(static_cast<uint64_t>(p.type2()));
        mix(static_cast<uint64_t>(p.substituteHP()));
        mix(static_cast<uint64_t>(p.lockedMoveSlot() + 2));
        mix(static_cast<uint64_t>(p.disabledMoveSlot() + 2));
        for (uint8_t i = 0; i < p.moveCount(); ++i) {
            mix(static_cast<uint64_t>(p.moveAt(i).id()));
            mix(static_cast<uint64_t>(p.moveAt(i).currentPP()));
        }
        for (std::size_t s = 0; s < kStatStageCount; ++s) {
            mix(static_cast<uint64_t>(p.statStage(static_cast<StatStage>(s)) + 8));
        }
    };
    mix(turn);
    mixPokemon(p1);
    mixPokemon(p2);
    for (uint64_t w : rng.state()) {
        mix(w);
    }
    return h;
}

uint8_t BattleEngine::forcedMoveSlot(const Pokemon& combatant) noexcept {
    if (combatant.isRecharging()) {
        return 0;
    }
    if (combatant.isCharging() || combatant.isThrashing() || combatant.isBiding()) {
        const int8_t locked = combatant.lockedMoveSlot();
        if (locked >= 0 && static_cast<uint8_t>(locked) < combatant.moveCount()) {
            return static_cast<uint8_t>(locked);
        }
    }
    if (!combatant.hasAnyUsableMove()) {
        return kStruggleSlot;
    }
    return kFreeChoiceSlot;
}

uint8_t BattleEngine::resolveMoveSlot(const Pokemon& combatant, uint8_t requestedSlot) noexcept {
    const uint8_t forced = forcedMoveSlot(combatant);
    if (forced != kFreeChoiceSlot) {
        return forced;
    }
    if (combatant.canUseMoveSlot(requestedSlot)) {
        return requestedSlot;
    }
    for (uint8_t i = 0; i < combatant.moveCount(); ++i) {
        if (combatant.canUseMoveSlot(i)) {
            return i;
        }
    }
    return kStruggleSlot;
}

void BattleEngine::stepTurn(BattleState& state,
                            uint8_t p1RequestedSlot,
                            uint8_t p2RequestedSlot,
                            EventSink* sink) noexcept {
    if (state.isOver()) {
        return;
    }

    ++state.turn;
    state.p1.clearTurnDamageTracking();
    state.p2.clearTurnDamageTracking();

    if (sink != nullptr) {
        BattleEvent turnEv{};
        turnEv.type = EventType::TurnStart;
        turnEv.value = static_cast<int32_t>(state.turn);
        sink->emit(turnEv);
    }

    const uint8_t p1Slot = resolveMoveSlot(state.p1, p1RequestedSlot);
    const uint8_t p2Slot = resolveMoveSlot(state.p2, p2RequestedSlot);

    const int p1Prio = slotMoveSpec(state.p1, p1Slot).priority;
    const int p2Prio = slotMoveSpec(state.p2, p2Slot).priority;

    uint8_t firstSide = 0;
    if (p2Prio > p1Prio) {
        firstSide = 1;
    } else if (p1Prio == p2Prio) {
        const int s1 = state.p1.effectiveSpeed();
        const int s2 = state.p2.effectiveSpeed();
        if (s2 > s1) {
            firstSide = 1;
        } else if (s1 == s2 && state.rng.rollPercent(50)) {
            firstSide = 1;
        }
    }

    const uint8_t secondSide = static_cast<uint8_t>(1U - firstSide);
    const uint8_t firstSlot = (firstSide == 0) ? p1Slot : p2Slot;
    const uint8_t secondSlot = (secondSide == 0) ? p1Slot : p2Slot;

    executeAction(state, firstSide, firstSlot, sink);
    if (!state.isOver()) {
        executeAction(state, secondSide, secondSlot, sink);
    }

    if (!state.p1.isFainted()) {
        applyEndOfTurn(state, 0, sink);
    }
    if (!state.p2.isFainted()) {
        applyEndOfTurn(state, 1, sink);
    }
}

void BattleEngine::executeAction(BattleState& state,
                                 uint8_t actorSide,
                                 uint8_t slot,
                                 EventSink* sink) noexcept {
    Pokemon& attacker = (actorSide == 0) ? state.p1 : state.p2;
    Pokemon& defender = (actorSide == 0) ? state.p2 : state.p1;

    if (attacker.isFainted() || defender.isFainted()) {
        return;
    }

    // 1. Hyper Beam recharge
    if (attacker.isRecharging()) {
        attacker.setRecharging(false);
        BattleEvent ev{};
        ev.type = EventType::Recharging;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        emitEvent(sink, ev);
        return;
    }

    // 2. Freeze
    if (attacker.status() == StatusCondition::FREEZE) {
        clearActiveLocks(attacker);
        BattleEvent ev{};
        ev.type = EventType::FrozenSolid;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        emitEvent(sink, ev);
        return;
    }

    // 3. Sleep
    if (attacker.status() == StatusCondition::SLEEP) {
        clearActiveLocks(attacker);
        attacker.decrementSleepTurns();
        BattleEvent ev{};
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        if (attacker.sleepTurns() > 0) {
            ev.type = EventType::FastAsleep;
            emitEvent(sink, ev);
            return;
        }
        attacker.clearStatus();
        ev.type = EventType::WokeUp;
        emitEvent(sink, ev);
        return;
    }

    // 4. Paralysis
    if (attacker.status() == StatusCondition::PARALYSIS && state.rng.rollPercent(25)) {
        clearActiveLocks(attacker);
        BattleEvent ev{};
        ev.type = EventType::FullyParalyzed;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        emitEvent(sink, ev);
        return;
    }

    // 5. Confusion
    if (attacker.isConfused()) {
        attacker.decrementConfusion();
        BattleEvent ev{};
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        if (!attacker.isConfused()) {
            ev.type = EventType::SnappedOutOfConfusion;
            emitEvent(sink, ev);
        } else if (state.rng.rollPercent(50)) {
            clearActiveLocks(attacker);
            const int selfDmg = DamageCalculator::calculateConfusionDamage(attacker, state.rng);
            const DamageOutcome out = attacker.takeDamage(selfDmg, true);
            ev.type = EventType::HurtInConfusion;
            ev.value = out.hpLost;
            ev.remainingHP = attacker.currentHP();
            ev.maxHP = attacker.maxHP();
            emitEvent(sink, ev);
            if (attacker.isFainted()) {
                BattleEvent faintEv{};
                faintEv.type = EventType::Fainted;
                faintEv.actorSide = actorSide;
                faintEv.actorSpecies = attacker.speciesId();
                faintEv.targetSpecies = attacker.speciesId();
                emitEvent(sink, faintEv);
            }
            return;
        }
    }

    const MoveSpec& spec = slotMoveSpec(attacker, slot);
    const MoveEffect fx = spec.specialEffect;

    // 6. Bide 
    if (fx == MoveEffect::BIDE) {
        if (!attacker.isBiding()) {
            if (slot != kStruggleSlot && slot < attacker.moveCount()) {
                attacker.moveAt(slot).usePP();
            }
            attacker.setLastUsedMove(spec.id);
            attacker.startBide(static_cast<int8_t>(slot), 2);
            BattleEvent ev{};
            ev.type = EventType::BideStart;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.moveId = spec.id;
            emitEvent(sink, ev);
        } else {
            attacker.decrementBide();
            if (attacker.bideTurns() > 0) {
                BattleEvent ev{};
                ev.type = EventType::BideStoring;
                ev.actorSide = actorSide;
                ev.actorSpecies = attacker.speciesId();
                ev.moveId = spec.id;
                emitEvent(sink, ev);
            } else {
                const int bideDmg = static_cast<int>(attacker.bideDamage()) * 2;
                attacker.clearBide();
                if (bideDmg > 0 && !defender.isSemiInvulnerable()) {
                    DamageOutcome out{};
                    applyDamageWithEvents(attacker, defender, actorSide, spec, bideDmg,
                                          1.0f, false, false, sink, out);
                    BattleEvent ev{};
                    ev.type = EventType::BideUnleash;
                    ev.actorSide = actorSide;
                    ev.actorSpecies = attacker.speciesId();
                    ev.targetSpecies = defender.speciesId();
                    ev.value = out.hpLost;
                    emitEvent(sink, ev);
                } else {
                    BattleEvent failEv{};
                    failEv.type = EventType::MoveFailed;
                    failEv.actorSide = actorSide;
                    failEv.actorSpecies = attacker.speciesId();
                    emitEvent(sink, failEv);
                }
            }
        }
        return;
    }

    // 7. Two-turn charging moves 
    if ((fx == MoveEffect::CHARGE_FIRST ||
         fx == MoveEffect::TWO_TURN_FLY ||
         fx == MoveEffect::TWO_TURN_DIG) &&
        !attacker.isCharging()) {
        const bool semiInvuln = (fx == MoveEffect::TWO_TURN_FLY || fx == MoveEffect::TWO_TURN_DIG);
        attacker.startCharge(static_cast<int8_t>(slot), semiInvuln);
        BattleEvent ev{};
        ev.type = EventType::Charging;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        ev.moveId = spec.id;
        emitEvent(sink, ev);
        return;
    }
    if (attacker.isCharging()) {
        attacker.clearCharge();
    }

    if (slot != kStruggleSlot && slot < attacker.moveCount() && !attacker.isThrashing()) {
        attacker.moveAt(slot).usePP();
    }
    
    if (fx != MoveEffect::RAGE) {
        attacker.setRaging(false);
    }

    attacker.setLastUsedMove(spec.id);
    executeMoveSpec(state, actorSide, slot, spec, 0, sink);
}

void BattleEngine::executeMoveSpec(BattleState& state,
                                   uint8_t actorSide,
                                   uint8_t slot,
                                   const MoveSpec& spec,
                                   int recursionDepth,
                                   EventSink* sink) noexcept {
    Pokemon& attacker = (actorSide == 0) ? state.p1 : state.p2;
    Pokemon& defender = (actorSide == 0) ? state.p2 : state.p1;
    const MoveEffect fx = spec.specialEffect;

    {
        BattleEvent useEv{};
        useEv.type = EventType::UsedMove;
        useEv.actorSide = actorSide;
        useEv.actorSpecies = attacker.speciesId();
        useEv.targetSpecies = defender.speciesId();
        useEv.moveId = spec.id;
        emitEvent(sink, useEv);
    }

    if (fx == MoveEffect::THRASH_LOCK && !attacker.isThrashing() && recursionDepth == 0) {
        attacker.startThrash(static_cast<int8_t>(slot),
                             static_cast<uint8_t>(state.rng.nextInt(2, 3)));
    }

    // Self-Destruct / Explosion
    if (fx == MoveEffect::FAINT_USER) {
        const float eff = TypeChart::getDualEffectiveness(spec.type, defender.type1(), defender.type2());
        attacker.faint();
        if (!defender.isSemiInvulnerable() && eff > 0.0f) {
            const DamageResult res =
                DamageCalculator::calculateDamage(attacker, defender, spec, state.rng, true);
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                                  res.effectiveness, res.isCritical, false, sink, out);
        } else if (eff == 0.0f) {
            BattleEvent ev{};
            ev.type = EventType::NoEffect;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.targetSpecies = defender.speciesId();
            emitEvent(sink, ev);
        } else {
            BattleEvent ev{};
            ev.type = EventType::Missed;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            emitEvent(sink, ev);
        }
        BattleEvent faintEv{};
        faintEv.type = EventType::Fainted;
        faintEv.actorSide = actorSide;
        faintEv.actorSpecies = attacker.speciesId();
        faintEv.targetSpecies = attacker.speciesId();
        emitEvent(sink, faintEv);
        return;
    }

    // Fly / Dig
    if (defender.isSemiInvulnerable() && targetsDefender(spec)) {
        BattleEvent missEv{};
        missEv.type = EventType::Missed;
        missEv.actorSide = actorSide;
        missEv.actorSpecies = attacker.speciesId();
        missEv.moveId = spec.id;
        emitEvent(sink, missEv);
        if (fx == MoveEffect::THRASH_LOCK && attacker.isThrashing()) {
            attacker.decrementThrash();
        }
        return;
    }

    // Accuracy check
    if (spec.accuracy > 0) {
        const int acc = effectiveMoveAccuracy(attacker, defender, spec);
        if (!state.rng.rollPercent(acc)) {
            BattleEvent missEv{};
            missEv.type = EventType::Missed;
            missEv.actorSide = actorSide;
            missEv.actorSpecies = attacker.speciesId();
            missEv.moveId = spec.id;
            emitEvent(sink, missEv);
            if (fx == MoveEffect::THRASH_LOCK && attacker.isThrashing()) {
                attacker.decrementThrash();
            }
            return;
        }
    }

    // Status moves 
    if (spec.category == Category::STATUS) {
        executeStatusMove(state, actorSide, slot, spec, recursionDepth, sink);
        return;
    }

    // Type immunity check
    const float effectiveness =
        (spec.id == MoveId::Struggle)
            ? 1.0f
            : TypeChart::getDualEffectiveness(spec.type, defender.type1(), defender.type2());
    if (effectiveness == 0.0f) {
        BattleEvent ev{};
        ev.type = EventType::NoEffect;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        ev.targetSpecies = defender.speciesId();
        emitEvent(sink, ev);
        return;
    }

    // Special attacking effects.
    switch (fx) {
        case MoveEffect::OHKO: {
            if (attacker.effectiveSpeed() < defender.effectiveSpeed()) {
                BattleEvent failEv{};
                failEv.type = EventType::MoveFailed;
                failEv.actorSide = actorSide;
                failEv.actorSpecies = attacker.speciesId();
                emitEvent(sink, failEv);
                return;
            }
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, defender.currentHP(),
                                  1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::FIXED_DAMAGE_CONST: {
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec,
                                  static_cast<int>(spec.effectParam), 1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::FIXED_DAMAGE_LEVEL: {
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec,
                                  attacker.level(), 1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::FIXED_DAMAGE_PSYWAVE: {
            const int lo = std::max(1, attacker.level() / 2);
            const int hi = std::max(lo, attacker.level() + attacker.level() / 2);
            const int dmg = state.rng.nextInt(lo, hi);
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, dmg,
                                  1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::FIXED_DAMAGE_HALF_HP: {
            const int dmg = std::max(1, defender.currentHP() / 2);
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, dmg,
                                  1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::COUNTER: {
            const int prevPhys = attacker.lastPhysicalDamageTaken();
            if (prevPhys <= 0) {
                BattleEvent failEv{};
                failEv.type = EventType::MoveFailed;
                failEv.actorSide = actorSide;
                failEv.actorSpecies = attacker.speciesId();
                emitEvent(sink, failEv);
                return;
            }
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, prevPhys * 2,
                                  1.0f, false, false, sink, out);
            return;
        }

        case MoveEffect::DREAM_EATER: {
            if (defender.status() != StatusCondition::SLEEP || defender.hasSubstitute()) {
                BattleEvent failEv{};
                failEv.type = EventType::MoveFailed;
                failEv.actorSide = actorSide;
                failEv.actorSpecies = attacker.speciesId();
                emitEvent(sink, failEv);
                return;
            }
            const DamageResult res =
                DamageCalculator::calculateDamage(attacker, defender, spec, state.rng);
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                                  res.effectiveness, res.isCritical, false, sink, out);
            if (out.hpLost > 0) {
                const int healed = attacker.heal(std::max(1, out.hpLost / 2));
                if (healed > 0) {
                    BattleEvent healEv{};
                    healEv.type = EventType::Healed;
                    healEv.actorSide = actorSide;
                    healEv.actorSpecies = attacker.speciesId();
                    healEv.value = healed;
                    healEv.remainingHP = attacker.currentHP();
                    healEv.maxHP = attacker.maxHP();
                    emitEvent(sink, healEv);
                }
            }
            return;
        }

        case MoveEffect::TRAP: {
            const DamageResult res =
                DamageCalculator::calculateDamage(attacker, defender, spec, state.rng);
            DamageOutcome out{};
            applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                                  res.effectiveness, res.isCritical, false, sink, out);
            if (!defender.isFainted() && !defender.isTrapped() && !out.hitSubstitute) {
                defender.startTrap(static_cast<uint8_t>(state.rng.nextInt(2, 5)));
            }
            return;
        }

        case MoveEffect::MULTI_HIT: {
            const int hits = rollGen1MultiHitCount(state.rng);
            for (int i = 0; i < hits && !defender.isFainted(); ++i) {
                const DamageResult res =
                    DamageCalculator::calculateDamage(attacker, defender, spec, state.rng);
                DamageOutcome out{};
                applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                                      res.effectiveness, res.isCritical, false, sink, out);
            }
            return;
        }

        case MoveEffect::DOUBLE_HIT: {
            for (int i = 0; i < 2 && !defender.isFainted(); ++i) {
                const DamageResult res =
                    DamageCalculator::calculateDamage(attacker, defender, spec, state.rng);
                DamageOutcome out{};
                applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                                      res.effectiveness, res.isCritical, false, sink, out);
                if (spec.statusEffect != StatusCondition::NONE && !out.hitSubstitute &&
                    !defender.isFainted() && defender.status() == StatusCondition::NONE &&
                    state.rng.rollPercent(spec.effectChance)) {
                    if (defender.setStatus(spec.statusEffect)) {
                        BattleEvent stEv{};
                        stEv.type = EventType::StatusApplied;
                        stEv.actorSide = actorSide;
                        stEv.actorSpecies = attacker.speciesId();
                        stEv.targetSpecies = defender.speciesId();
                        stEv.status = spec.statusEffect;
                        emitEvent(sink, stEv);
                    }
                }
            }
            return;
        }

        default:
            break;
    }


    const DamageResult res =
        DamageCalculator::calculateDamage(attacker, defender, spec, state.rng);
    DamageOutcome out{};
    applyDamageWithEvents(attacker, defender, actorSide, spec, res.damage,
                          res.effectiveness, res.isCritical, false, sink, out);

    if (fx == MoveEffect::DRAIN && out.hpLost > 0 && !out.hitSubstitute) {
        const int healed = attacker.heal(std::max(1, out.hpLost / 2));
        if (healed > 0) {
            BattleEvent healEv{};
            healEv.type = EventType::Healed;
            healEv.actorSide = actorSide;
            healEv.actorSpecies = attacker.speciesId();
            healEv.value = healed;
            healEv.remainingHP = attacker.currentHP();
            healEv.maxHP = attacker.maxHP();
            emitEvent(sink, healEv);
        }
    } else if (fx == MoveEffect::RECOIL && out.hpLost > 0) {
        const int recoil = std::max(1, out.hpLost / 4);
        const DamageOutcome recoilOut = attacker.takeDamage(recoil, true);
        BattleEvent recEv{};
        recEv.type = EventType::RecoilDamage;
        recEv.actorSide = actorSide;
        recEv.actorSpecies = attacker.speciesId();
        recEv.value = recoilOut.hpLost;
        recEv.remainingHP = attacker.currentHP();
        recEv.maxHP = attacker.maxHP();
        emitEvent(sink, recEv);
        if (attacker.isFainted()) {
            BattleEvent faintEv{};
            faintEv.type = EventType::Fainted;
            faintEv.actorSide = actorSide;
            faintEv.actorSpecies = attacker.speciesId();
            faintEv.targetSpecies = attacker.speciesId();
            emitEvent(sink, faintEv);
        }
    } else if (fx == MoveEffect::RAGE && !attacker.isFainted()) {
        attacker.setRaging(true);
    }

    // Secondary status roll
    if (spec.statusEffect != StatusCondition::NONE && !out.hitSubstitute &&
        !defender.isFainted() && defender.status() == StatusCondition::NONE &&
        state.rng.rollPercent(spec.effectChance)) {
        const uint8_t sleepTurns =
            (spec.statusEffect == StatusCondition::SLEEP)
                ? static_cast<uint8_t>(state.rng.nextInt(1, 3))
                : 0;
        if (defender.setStatus(spec.statusEffect, sleepTurns)) {
            BattleEvent stEv{};
            stEv.type = EventType::StatusApplied;
            stEv.actorSide = actorSide;
            stEv.actorSpecies = attacker.speciesId();
            stEv.targetSpecies = defender.speciesId();
            stEv.status = spec.statusEffect;
            emitEvent(sink, stEv);
        }
    }

    // Hyper Beam recharge 
    if (fx == MoveEffect::RECHARGE_AFTER && !defender.isFainted() && !attacker.isFainted()) {
        attacker.setRecharging(true);
    }

    if (fx == MoveEffect::THRASH_LOCK && attacker.isThrashing()) {
        attacker.decrementThrash();
        if (!attacker.isThrashing() && !attacker.isFainted()) {
            attacker.setConfused(static_cast<uint8_t>(state.rng.nextInt(2, 5)));
            BattleEvent confEv{};
            confEv.type = EventType::ConfusedFromFatigue;
            confEv.actorSide = actorSide;
            confEv.actorSpecies = attacker.speciesId();
            emitEvent(sink, confEv);
        }
    }
}

void BattleEngine::executeStatusMove(BattleState& state,
                                     uint8_t actorSide,
                                     uint8_t slot,
                                     const MoveSpec& spec,
                                     int recursionDepth,
                                     EventSink* sink) noexcept {
    Pokemon& attacker = (actorSide == 0) ? state.p1 : state.p2;
    Pokemon& defender = (actorSide == 0) ? state.p2 : state.p1;

    auto emitFail = [&]() noexcept {
        BattleEvent ev{};
        ev.type = EventType::MoveFailed;
        ev.actorSide = actorSide;
        ev.actorSpecies = attacker.speciesId();
        emitEvent(sink, ev);
    };

    switch (spec.specialEffect) {
        case MoveEffect::APPLY_STATUS: {
            if (defender.status() != StatusCondition::NONE || defender.hasSubstitute()) {
                emitFail();
                return;
            }
            if (spec.type == Type::ELECTRIC &&
                (defender.type1() == Type::GROUND || defender.type2() == Type::GROUND)) {
                BattleEvent ev{};
                ev.type = EventType::NoEffect;
                ev.actorSide = actorSide;
                ev.actorSpecies = attacker.speciesId();
                ev.targetSpecies = defender.speciesId();
                emitEvent(sink, ev);
                return;
            }
            if (spec.statusEffect == StatusCondition::POISON &&
                (defender.type1() == Type::POISON || defender.type2() == Type::POISON)) {
                BattleEvent ev{};
                ev.type = EventType::NoEffect;
                ev.actorSide = actorSide;
                ev.actorSpecies = attacker.speciesId();
                ev.targetSpecies = defender.speciesId();
                emitEvent(sink, ev);
                return;
            }
            const uint8_t sleepTurns =
                (spec.statusEffect == StatusCondition::SLEEP)
                    ? static_cast<uint8_t>(state.rng.nextInt(1, 7))
                    : 0;
            const bool isToxic = (spec.effectParam == 1);
            defender.setStatus(spec.statusEffect, sleepTurns, isToxic);
            BattleEvent ev{};
            ev.type = EventType::StatusApplied;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.targetSpecies = defender.speciesId();
            ev.status = spec.statusEffect;
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::STAT_CHANGE: {
            const bool onDefender = (spec.statDelta < 0);
            Pokemon& target = onDefender ? defender : attacker;
            if (onDefender && target.hasSubstitute()) {
                emitFail();
                return;
            }
            if (onDefender && target.mistActive()) {
                BattleEvent ev{};
                ev.type = EventType::MistBlocked;
                ev.actorSide = actorSide;
                ev.actorSpecies = attacker.speciesId();
                ev.targetSpecies = defender.speciesId();
                emitEvent(sink, ev);
                return;
            }
            const int8_t applied = target.applyStatChange(spec.statTarget, spec.statDelta, onDefender);
            if (applied == 0) {
                emitFail();
                return;
            }
            BattleEvent ev{};
            ev.type = EventType::StatChanged;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.targetSpecies = target.speciesId();
            ev.stat = spec.statTarget;
            ev.value = applied;
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::REST: {
            if (attacker.currentHP() == attacker.maxHP() &&
                attacker.status() == StatusCondition::NONE) {
                emitFail();
                return;
            }
            const int healed = attacker.maxHP() - attacker.currentHP();
            attacker.fullHeal();
            attacker.setStatus(StatusCondition::SLEEP, 2);
            BattleEvent healEv{};
            healEv.type = EventType::Healed;
            healEv.actorSide = actorSide;
            healEv.actorSpecies = attacker.speciesId();
            healEv.value = healed;
            healEv.remainingHP = attacker.currentHP();
            healEv.maxHP = attacker.maxHP();
            emitEvent(sink, healEv);

            BattleEvent slpEv{};
            slpEv.type = EventType::StatusApplied;
            slpEv.actorSide = actorSide;
            slpEv.actorSpecies = attacker.speciesId();
            slpEv.targetSpecies = attacker.speciesId();
            slpEv.status = StatusCondition::SLEEP;
            emitEvent(sink, slpEv);
            return;
        }

        case MoveEffect::HEAL_HALF: {
            if (attacker.currentHP() == attacker.maxHP()) {
                emitFail();
                return;
            }
            const int healed = attacker.heal(std::max(1, attacker.maxHP() / 2));
            BattleEvent healEv{};
            healEv.type = EventType::Healed;
            healEv.actorSide = actorSide;
            healEv.actorSpecies = attacker.speciesId();
            healEv.value = healed;
            healEv.remainingHP = attacker.currentHP();
            healEv.maxHP = attacker.maxHP();
            emitEvent(sink, healEv);
            return;
        }

        case MoveEffect::LEECH_SEED: {
            if (defender.isSeeded() || defender.hasSubstitute() ||
                defender.type1() == Type::GRASS || defender.type2() == Type::GRASS) {
                emitFail();
                return;
            }
            defender.setSeeded(true);
            return;
        }

        case MoveEffect::CONFUSE_TARGET: {
            if (defender.isConfused() || defender.hasSubstitute()) {
                emitFail();
                return;
            }
            defender.setConfused(static_cast<uint8_t>(state.rng.nextInt(2, 5)));
            return;
        }

        case MoveEffect::DISABLE: {
            if (defender.isDisabled() || defender.moveCount() == 0) {
                emitFail();
                return;
            }
            std::array<uint8_t, Pokemon::kMaxMoves> candidates{};
            uint8_t count = 0;
            for (uint8_t i = 0; i < defender.moveCount(); ++i) {
                if (defender.moveAt(i).currentPP() > 0) {
                    candidates[count++] = i;
                }
            }
            if (count == 0) {
                emitFail();
                return;
            }
            const uint8_t targetSlot = candidates[static_cast<std::size_t>(state.rng.nextInt(0, count - 1))];
            defender.applyDisable(static_cast<int8_t>(targetSlot),
                                  static_cast<uint8_t>(state.rng.nextInt(2, 6)));
            BattleEvent ev{};
            ev.type = EventType::MoveDisabled;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.targetSpecies = defender.speciesId();
            ev.moveId = defender.moveAt(targetSlot).id();
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::SUBSTITUTE: {
            const int subHP = attacker.maxHP() / 4;
            if (attacker.hasSubstitute() || subHP <= 0 || attacker.currentHP() <= subHP) {
                emitFail();
                return;
            }
            attacker.takeDamage(subHP, true);
            attacker.createSubstitute(static_cast<uint16_t>(subHP));
            BattleEvent ev{};
            ev.type = EventType::SubstituteCreated;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.value = subHP;
            ev.remainingHP = attacker.currentHP();
            ev.maxHP = attacker.maxHP();
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::HAZE: {
            attacker.resetStatStages();
            defender.resetStatStages();
            attacker.clearConfusion();
            defender.clearConfusion();
            attacker.setMist(false);
            defender.setMist(false);
            attacker.setSeeded(false);
            defender.setSeeded(false);
            BattleEvent ev{};
            ev.type = EventType::HazeReset;
            ev.actorSide = actorSide;
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::MIST: {
            attacker.setMist(true);
            return;
        }

        case MoveEffect::TRANSFORM: {
            attacker.transformInto(defender);
            BattleEvent ev{};
            ev.type = EventType::Transformed;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            ev.targetSpecies = defender.speciesId();
            emitEvent(sink, ev);
            return;
        }

        case MoveEffect::CONVERSION: {
            attacker.setTypes(defender.type1(), defender.type2());
            return;
        }

        case MoveEffect::MIMIC: {
            const MoveId last = defender.lastUsedMove();
            if (last == MoveId::Count || last == MoveId::Struggle ||
                slot == kStruggleSlot || slot >= attacker.moveCount()) {
                emitFail();
                return;
            }
            attacker.moveAt(slot) = MoveDatabase::getMove(last);
            return;
        }

        case MoveEffect::MIRROR_MOVE: {
            const MoveId last = defender.lastUsedMove();
            if (recursionDepth >= 1 || last == MoveId::Count ||
                last == MoveId::MirrorMove || last == MoveId::Struggle) {
                emitFail();
                return;
            }
            executeMoveSpec(state, actorSide, slot, getMoveSpec(last), recursionDepth + 1, sink);
            return;
        }

        case MoveEffect::METRONOME: {
            if (recursionDepth >= 1) {
                emitFail();
                return;
            }
            MoveId picked = MoveId::Tackle;
            for (int tries = 0; tries < 8; ++tries) {
                const auto idx = static_cast<uint16_t>(
                    state.rng.nextInt(0, static_cast<int>(kMoveCount) - 2));
                const MoveId candidate = static_cast<MoveId>(idx);
                if (candidate != MoveId::Metronome && candidate != MoveId::MirrorMove &&
                    candidate != MoveId::Mimic && candidate != MoveId::Transform &&
                    candidate != MoveId::Struggle) {
                    picked = candidate;
                    break;
                }
            }
            executeMoveSpec(state, actorSide, slot, getMoveSpec(picked), recursionDepth + 1, sink);
            return;
        }

        case MoveEffect::NO_OP:
        default: {
            BattleEvent ev{};
            ev.type = EventType::NothingHappened;
            ev.actorSide = actorSide;
            ev.actorSpecies = attacker.speciesId();
            emitEvent(sink, ev);
            return;
        }
    }
}

void BattleEngine::applyEndOfTurn(BattleState& state, uint8_t side, EventSink* sink) noexcept {
    Pokemon& self = (side == 0) ? state.p1 : state.p2;
    Pokemon& opp = (side == 0) ? state.p2 : state.p1;

    self.decrementDisable();

    if (self.status() == StatusCondition::BURN || self.status() == StatusCondition::POISON) {
        int dmg = std::max(1, self.maxHP() / 16);
        if (self.status() == StatusCondition::POISON && self.isBadlyPoisoned()) {
            const uint8_t k = self.incrementToxicCounter();
            dmg = std::max(1, (self.maxHP() * static_cast<int>(k)) / 16);
        }
        const DamageOutcome out = self.takeDamage(dmg, true);
        BattleEvent ev{};
        ev.type = EventType::EndOfTurnDamage;
        ev.actorSide = side;
        ev.actorSpecies = self.speciesId();
        ev.status = self.status();
        ev.value = out.hpLost;
        ev.remainingHP = self.currentHP();
        ev.maxHP = self.maxHP();
        emitEvent(sink, ev);
    }

    if (!self.isFainted() && self.isSeeded()) {
        const int sap = std::max(1, self.maxHP() / 16);
        const DamageOutcome out = self.takeDamage(sap, true);
        BattleEvent ev{};
        ev.type = EventType::LeechSeedDrain;
        ev.actorSide = side;
        ev.actorSpecies = self.speciesId();
        ev.targetSpecies = opp.speciesId();
        ev.value = out.hpLost;
        ev.remainingHP = self.currentHP();
        ev.maxHP = self.maxHP();
        emitEvent(sink, ev);

        if (!opp.isFainted() && out.hpLost > 0) {
            const int healed = opp.heal(out.hpLost);
            if (healed > 0) {
                BattleEvent healEv{};
                healEv.type = EventType::Healed;
                healEv.actorSide = static_cast<uint8_t>(1U - side);
                healEv.actorSpecies = opp.speciesId();
                healEv.value = healed;
                healEv.remainingHP = opp.currentHP();
                healEv.maxHP = opp.maxHP();
                emitEvent(sink, healEv);
            }
        }
    }

    if (!self.isFainted() && self.isTrapped()) {
        const int trapDmg = std::max(1, self.maxHP() / 16);
        const DamageOutcome out = self.takeDamage(trapDmg, true);
        self.decrementTrap();
        BattleEvent ev{};
        ev.type = EventType::EndOfTurnDamage;
        ev.actorSide = side;
        ev.actorSpecies = self.speciesId();
        ev.value = out.hpLost;
        ev.remainingHP = self.currentHP();
        ev.maxHP = self.maxHP();
        emitEvent(sink, ev);
    }

    if (self.isFainted()) {
        BattleEvent faintEv{};
        faintEv.type = EventType::Fainted;
        faintEv.actorSide = static_cast<uint8_t>(1U - side);
        faintEv.actorSpecies = opp.speciesId();
        faintEv.targetSpecies = self.speciesId();
        emitEvent(sink, faintEv);
    }
}

BattleResult BattleEngine::runBattle(BattleState& state,
                                     Agent& p1Agent,
                                     Agent& p2Agent,
                                     EventSink* sink,
                                     uint32_t maxTurns) {
    if (sink != nullptr) {
        BattleEvent startEv{};
        startEv.type = EventType::BattleStart;
        startEv.actorSpecies = state.p1.speciesId();
        startEv.targetSpecies = state.p2.speciesId();
        sink->emit(startEv);
    }

    while (!state.isOver() && state.turn < maxTurns) {
        const uint8_t f1 = forcedMoveSlot(state.p1);
        const uint8_t f2 = forcedMoveSlot(state.p2);
        const uint8_t s1 = (f1 == kFreeChoiceSlot) ? p1Agent.chooseMove(state, 0) : f1;
        const uint8_t s2 = (f2 == kFreeChoiceSlot) ? p2Agent.chooseMove(state, 1) : f2;
        stepTurn(state, s1, s2, sink);
    }

    BattleResult res{};
    res.winner = state.winner();
    res.turns = state.turn;
    res.finalHash = state.stateHash();

    if (sink != nullptr) {
        BattleEvent endEv{};
        endEv.type = EventType::BattleEnd;
        endEv.value = res.winner;
        endEv.remainingHP = static_cast<int32_t>(res.turns);
        if (res.winner == 0) endEv.actorSpecies = state.p1.speciesId();
        else if (res.winner == 1) endEv.actorSpecies = state.p2.speciesId();
        sink->emit(endEv);
    }
    return res;
}

}