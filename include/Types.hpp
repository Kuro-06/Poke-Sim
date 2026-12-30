#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace pokesim {

enum class Type : uint8_t {
    NONE = 0,
    NORMAL,
    FIRE,
    WATER,
    GRASS,
    ELECTRIC,
    ICE,
    FIGHTING,
    POISON,
    GROUND,
    FLYING,
    PSYCHIC,
    BUG,
    ROCK,
    GHOST,
    DRAGON,
    COUNT
};

inline constexpr std::size_t kTypeCount = static_cast<std::size_t>(Type::COUNT);

enum class Category : uint8_t {
    PHYSICAL = 0,
    SPECIAL,
    STATUS
};

enum class StatusCondition : uint8_t {
    NONE = 0,
    POISON,
    BURN,
    PARALYSIS,
    SLEEP,
    FREEZE
};

enum class StatStage : uint8_t {
    ATTACK = 0,
    DEFENSE,
    SPECIAL,
    SPEED,
    ACCURACY,
    EVASION,
    CRIT_RATE,
    COUNT
};

inline constexpr std::size_t kStatStageCount = static_cast<std::size_t>(StatStage::COUNT);

enum class MoveEffect : uint8_t {
    NONE = 0,
    CHARGE_FIRST,
    TWO_TURN_DIG,
    TWO_TURN_FLY,
    RECHARGE_AFTER,
    RECOIL,
    HIGH_CRIT,
    MULTI_HIT,
    DOUBLE_HIT,
    TRAP,
    THRASH_LOCK,
    FAINT_USER,
    BIDE,
    OHKO,
    FIXED_DAMAGE_CONST,
    FIXED_DAMAGE_LEVEL,
    FIXED_DAMAGE_PSYWAVE,
    FIXED_DAMAGE_HALF_HP,
    DRAIN,
    DREAM_EATER,
    COUNTER,
    RAGE,
    APPLY_STATUS,
    STAT_CHANGE,
    REST,
    HEAL_HALF,
    LEECH_SEED,
    CONFUSE_TARGET,
    DISABLE,
    SUBSTITUTE,
    HAZE,
    MIST,
    TRANSFORM,
    MIRROR_MOVE,
    MIMIC,
    METRONOME,
    CONVERSION,
    NO_OP
};

enum class SpeciesId : uint16_t {
    Bulbasaur = 0, Ivysaur, Venusaur,
    Charmander, Charmeleon, Charizard,
    Squirtle, Wartortle, Blastoise,
    Caterpie, Metapod, Butterfree,
    Weedle, Kakuna, Beedrill,
    Pidgey, Pidgeotto, Pidgeot,
    Rattata, Raticate,
    Spearow, Fearow,
    Ekans, Arbok,
    Pikachu, Raichu,
    Sandshrew, Sandslash,
    NidoranF, Nidorina, Nidoqueen,
    NidoranM, Nidorino, Nidoking,
    Clefairy, Clefable,
    Vulpix, Ninetales,
    Jigglypuff, Wigglytuff,
    Zubat, Golbat,
    Oddish, Gloom, Vileplume,
    Paras, Parasect,
    Venonat, Venomoth,
    Diglett, Dugtrio,
    Meowth, Persian,
    Psyduck, Golduck,
    Mankey, Primeape,
    Growlithe, Arcanine,
    Poliwag, Poliwhirl, Poliwrath,
    Abra, Kadabra, Alakazam,
    Machop, Machoke, Machamp,
    Bellsprout, Weepinbell, Victreebel,
    Tentacool, Tentacruel,
    Geodude, Graveler, Golem,
    Ponyta, Rapidash,
    Slowpoke, Slowbro,
    Magnemite, Magneton,
    Farfetchd,
    Doduo, Dodrio,
    Seel, Dewgong,
    Grimer, Muk,
    Shellder, Cloyster,
    Gastly, Haunter, Gengar,
    Onix,
    Drowzee, Hypno,
    Krabby, Kingler,
    Voltorb, Electrode,
    Exeggcute, Exeggutor,
    Cubone, Marowak,
    Hitmonlee, Hitmonchan,
    Lickitung,
    Koffing, Weezing,
    Rhyhorn, Rhydon,
    Chansey,
    Tangela,
    Kangaskhan,
    Horsea, Seadra,
    Goldeen, Seaking,
    Staryu, Starmie,
    MrMime,
    Scyther,
    Jynx,
    Electabuzz,
    Magmar,
    Pinsir,
    Tauros,
    Magikarp, Gyarados,
    Lapras,
    Ditto,
    Eevee, Vaporeon, Jolteon, Flareon,
    Porygon,
    Omanyte, Omastar,
    Kabuto, Kabutops,
    Aerodactyl,
    Snorlax,
    Articuno, Zapdos, Moltres,
    Dratini, Dragonair, Dragonite,
    Mewtwo, Mew,
    Count
};

inline constexpr std::size_t kSpeciesCount = static_cast<std::size_t>(SpeciesId::Count);
static_assert(kSpeciesCount == 151, "Gen 1 Pokedex must contain exactly 151 species");

enum class MoveId : uint16_t {
    // NORMAL - Physical
    Tackle = 0, Scratch, Pound, Cut, ViseGrip, Stomp, HornAttack, Headbutt,
    Slam, MegaPunch, BodySlam, Strength, TakeDown, DoubleEdge, SkullBash,
    MegaKick, PayDay, QuickAttack, HyperFang, DizzyPunch, EggBomb, Slash,
    Barrage, CometPunch, DoubleSlap, FurySwipes, SpikeCannon, Bind, Wrap,
    Thrash, Rage, SelfDestruct, Explosion, Bide, Guillotine, HornDrill,
    Counter, SuperFang, Constrict,
    // NORMAL - Special
    HyperBeam, Swift, TriAttack, SonicBoom, NightShade, Psywave, DragonRage, RazorWind,
    // STATUS (and Lick)
    Growl, TailWhip, Leer, Screech, Harden, DefenseCurl, Withdraw, Sharpen,
    Growth, Meditate, SwordsDance, Agility, Amnesia, Barrier, AcidArmor,
    DoubleTeam, Minimize, FocusEnergy, SandAttack, Flash, Kinesis, Smokescreen,
    Roar, Whirlwind, Disable, Supersonic, ConfuseRay, Sing, Hypnosis,
    LovelyKiss, Spore, SleepPowder, StunSpore, Glare, ThunderWave, PoisonGas,
    PoisonPowder, Toxic, LeechSeed, StringShot, LightScreen, Reflect, Mist,
    Haze, Recover, SoftBoiled, Rest, Substitute, Mimic, Metronome, Conversion,
    Transform, MirrorMove, Teleport, Splash, Lick,
    // FIRE
    Ember, FirePunch, Flamethrower, FireBlast, FireSpin,
    // WATER
    WaterGun, Bubble, BubbleBeam, Surf, HydroPump, Waterfall, Clamp, Crabhammer,
    // ELECTRIC
    ThunderShock, ThunderPunch, Thunderbolt, Thunder,
    // GRASS
    VineWhip, RazorLeaf, Absorb, MegaDrain, SolarBeam, PetalDance,
    // ICE
    IcePunch, IceBeam, Blizzard,
    // FIGHTING
    KarateChop, DoubleKick, LowKick, RollingKick, JumpKick, HighJumpKick,
    SeismicToss, Submission,
    // POISON
    PoisonSting, Acid, Smog, Sludge, Twineedle,
    // GROUND
    Earthquake, Fissure, Dig, BoneClub, Bonemerang,
    // FLYING
    Gust, Peck, WingAttack, DrillPeck, Fly, SkyAttack,
    // PSYCHIC
    Confusion, Psybeam, Psychic, DreamEater,
    // BUG
    LeechLife, PinMissile, FuryAttack,
    // ROCK
    RockThrow, RockSlide,
    // MISC
    Struggle,
    Count
};

inline constexpr std::size_t kMoveCount = static_cast<std::size_t>(MoveId::Count);
static_assert(kMoveCount == 163, "Move table must contain exactly 163 moves");

constexpr std::string_view typeName(Type t) noexcept {
    switch (t) {
        case Type::NONE:     return "None";
        case Type::NORMAL:   return "Normal";
        case Type::FIRE:     return "Fire";
        case Type::WATER:    return "Water";
        case Type::GRASS:    return "Grass";
        case Type::ELECTRIC: return "Electric";
        case Type::ICE:      return "Ice";
        case Type::FIGHTING: return "Fighting";
        case Type::POISON:   return "Poison";
        case Type::GROUND:   return "Ground";
        case Type::FLYING:   return "Flying";
        case Type::PSYCHIC:  return "Psychic";
        case Type::BUG:      return "Bug";
        case Type::ROCK:     return "Rock";
        case Type::GHOST:    return "Ghost";
        case Type::DRAGON:   return "Dragon";
        default:             return "Unknown";
    }
}

constexpr std::string_view statusName(StatusCondition s) noexcept {
    switch (s) {
        case StatusCondition::NONE:      return "None";
        case StatusCondition::POISON:    return "Poisoned";
        case StatusCondition::BURN:      return "Burned";
        case StatusCondition::PARALYSIS: return "Paralyzed";
        case StatusCondition::SLEEP:     return "Asleep";
        case StatusCondition::FREEZE:    return "Frozen";
    }
    return "Unknown";
}

constexpr std::string_view statStageName(StatStage stat) noexcept {
    switch (stat) {
        case StatStage::ATTACK:    return "Attack";
        case StatStage::DEFENSE:   return "Defense";
        case StatStage::SPECIAL:   return "Special";
        case StatStage::SPEED:     return "Speed";
        case StatStage::ACCURACY:  return "Accuracy";
        case StatStage::EVASION:   return "Evasion";
        case StatStage::CRIT_RATE: return "Crit Rate";
        default:                   return "Stat";
    }
}

}
