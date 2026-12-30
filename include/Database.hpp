#pragma once

#include "Move.hpp"
#include "Types.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <type_traits>

namespace pokesim {

class Pokemon;

// Immutable compile-time species
struct SpeciesSpec {
    SpeciesId id;
    std::string_view name;
    Type type1;
    Type type2; // Type::NONE
    uint16_t baseHP;
    uint16_t baseAttack;
    uint16_t baseDefense;
    uint16_t baseSpecial;
    uint16_t baseSpeed;
};

static_assert(std::is_trivially_copyable_v<SpeciesSpec>, "SpeciesSpec must be trivially copyable");

namespace detail {

template <typename IdT>
struct NameIndexEntry {
    std::string_view name{};
    IdT id{};
};

constexpr bool svLess(std::string_view a, std::string_view b) noexcept {
    const std::size_t n = a.size() < b.size() ? a.size() : b.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (a[i] != b[i]) {
            return static_cast<unsigned char>(a[i]) < static_cast<unsigned char>(b[i]);
        }
    }
    return a.size() < b.size();
}

template <typename SpecT, typename IdT, std::size_t N>
constexpr std::array<NameIndexEntry<IdT>, N> buildSortedNameIndex(
    const std::array<SpecT, N>& table) noexcept {
    std::array<NameIndexEntry<IdT>, N> index{};
    for (std::size_t i = 0; i < N; ++i) {
        index[i] = NameIndexEntry<IdT>{table[i].name, table[i].id};
    }
    // Compile-time insertion sort
    for (std::size_t i = 1; i < N; ++i) {
        const auto key = index[i];
        std::size_t j = i;
        while (j > 0 && svLess(key.name, index[j - 1].name)) {
            index[j] = index[j - 1];
            --j;
        }
        index[j] = key;
    }
    return index;
}

template <typename IdT, std::size_t N>
constexpr std::optional<IdT> binarySearchName(
    const std::array<NameIndexEntry<IdT>, N>& sorted,
    std::string_view query) noexcept {
    std::size_t lo = 0;
    std::size_t hi = N;
    while (lo < hi) {
        const std::size_t mid = lo + (hi - lo) / 2;
        if (sorted[mid].name == query) {
            return sorted[mid].id;
        }
        if (svLess(sorted[mid].name, query)) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return std::nullopt;
}

} 

inline constexpr std::array<SpeciesSpec, kSpeciesCount> kSpeciesTable = {{
    // Bulbasaur line
    {SpeciesId::Bulbasaur,  "Bulbasaur",  Type::GRASS,    Type::POISON,   45,  49,  49,  65,  45},
    {SpeciesId::Ivysaur,    "Ivysaur",    Type::GRASS,    Type::POISON,   60,  62,  63,  80,  60},
    {SpeciesId::Venusaur,   "Venusaur",   Type::GRASS,    Type::POISON,   80,  82,  83, 100,  80},
    // Charmander line
    {SpeciesId::Charmander, "Charmander", Type::FIRE,     Type::NONE,     39,  52,  43,  50,  65},
    {SpeciesId::Charmeleon, "Charmeleon", Type::FIRE,     Type::NONE,     58,  64,  58,  65,  80},
    {SpeciesId::Charizard,  "Charizard",  Type::FIRE,     Type::FLYING,   78,  84,  78,  85, 100},
    // Squirtle line
    {SpeciesId::Squirtle,   "Squirtle",   Type::WATER,    Type::NONE,     44,  48,  65,  50,  43},
    {SpeciesId::Wartortle,  "Wartortle",  Type::WATER,    Type::NONE,     59,  63,  80,  65,  58},
    {SpeciesId::Blastoise,  "Blastoise",  Type::WATER,    Type::NONE,     79,  83, 100,  85,  78},
    // Caterpie line
    {SpeciesId::Caterpie,   "Caterpie",   Type::BUG,      Type::NONE,     45,  30,  35,  20,  45},
    {SpeciesId::Metapod,    "Metapod",    Type::BUG,      Type::NONE,     50,  20,  55,  25,  30},
    {SpeciesId::Butterfree, "Butterfree", Type::BUG,      Type::FLYING,   60,  45,  50,  80,  70},
    // Weedle line
    {SpeciesId::Weedle,     "Weedle",     Type::BUG,      Type::POISON,   40,  35,  30,  20,  50},
    {SpeciesId::Kakuna,     "Kakuna",     Type::BUG,      Type::POISON,   45,  25,  50,  25,  35},
    {SpeciesId::Beedrill,   "Beedrill",   Type::BUG,      Type::POISON,   65,  80,  40,  45,  75},
    // Pidgey line
    {SpeciesId::Pidgey,     "Pidgey",     Type::NORMAL,   Type::FLYING,   40,  45,  40,  35,  56},
    {SpeciesId::Pidgeotto,  "Pidgeotto",  Type::NORMAL,   Type::FLYING,   63,  60,  55,  50,  71},
    {SpeciesId::Pidgeot,    "Pidgeot",    Type::NORMAL,   Type::FLYING,   83,  80,  75,  70,  91},
    // Rattata line
    {SpeciesId::Rattata,    "Rattata",    Type::NORMAL,   Type::NONE,     30,  56,  35,  25,  72},
    {SpeciesId::Raticate,   "Raticate",   Type::NORMAL,   Type::NONE,     55,  81,  60,  50,  97},
    // Spearow line
    {SpeciesId::Spearow,    "Spearow",    Type::NORMAL,   Type::FLYING,   40,  60,  30,  31,  70},
    {SpeciesId::Fearow,     "Fearow",     Type::NORMAL,   Type::FLYING,   65,  90,  65,  61, 100},
    // Ekans line
    {SpeciesId::Ekans,      "Ekans",      Type::POISON,   Type::NONE,     35,  60,  44,  40,  55},
    {SpeciesId::Arbok,      "Arbok",      Type::POISON,   Type::NONE,     60,  85,  69,  65,  80},
    // Pikachu line
    {SpeciesId::Pikachu,    "Pikachu",    Type::ELECTRIC, Type::NONE,     35,  55,  40,  50,  90},
    {SpeciesId::Raichu,     "Raichu",     Type::ELECTRIC, Type::NONE,     60,  90,  55,  90, 100},
    // Sandshrew line
    {SpeciesId::Sandshrew,  "Sandshrew",  Type::GROUND,   Type::NONE,     50,  75,  85,  30,  40},
    {SpeciesId::Sandslash,  "Sandslash",  Type::GROUND,   Type::NONE,     75, 100, 110,  55,  65},
    // Nidoran lines
    {SpeciesId::NidoranF,   "NidoranF",   Type::POISON,   Type::NONE,     55,  47,  52,  40,  41},
    {SpeciesId::Nidorina,   "Nidorina",   Type::POISON,   Type::NONE,     70,  62,  67,  55,  56},
    {SpeciesId::Nidoqueen,  "Nidoqueen",  Type::POISON,   Type::GROUND,   90,  82,  87,  75,  76},
    {SpeciesId::NidoranM,   "NidoranM",   Type::POISON,   Type::NONE,     46,  57,  40,  40,  50},
    {SpeciesId::Nidorino,   "Nidorino",   Type::POISON,   Type::NONE,     61,  72,  57,  55,  65},
    {SpeciesId::Nidoking,   "Nidoking",   Type::POISON,   Type::GROUND,   81,  92,  77,  85,  85},
    // Clefairy line
    {SpeciesId::Clefairy,   "Clefairy",   Type::NORMAL,   Type::NONE,     70,  45,  48,  60,  35},
    {SpeciesId::Clefable,   "Clefable",   Type::NORMAL,   Type::NONE,     95,  70,  73,  85,  60},
    // Vulpix line
    {SpeciesId::Vulpix,     "Vulpix",     Type::FIRE,     Type::NONE,     38,  41,  40,  65,  65},
    {SpeciesId::Ninetales,  "Ninetales",  Type::FIRE,     Type::NONE,     73,  76,  75, 100, 100},
    // Jigglypuff line
    {SpeciesId::Jigglypuff, "Jigglypuff", Type::NORMAL,   Type::NONE,    115,  45,  20,  25,  20},
    {SpeciesId::Wigglytuff, "Wigglytuff", Type::NORMAL,   Type::NONE,    140,  70,  45,  50,  45},
    // Zubat line
    {SpeciesId::Zubat,      "Zubat",      Type::POISON,   Type::FLYING,   40,  45,  35,  40,  55},
    {SpeciesId::Golbat,     "Golbat",     Type::POISON,   Type::FLYING,   75,  80,  70,  75,  90},
    // Oddish line
    {SpeciesId::Oddish,     "Oddish",     Type::GRASS,    Type::POISON,   45,  50,  55,  75,  30},
    {SpeciesId::Gloom,      "Gloom",      Type::GRASS,    Type::POISON,   60,  65,  70,  85,  40},
    {SpeciesId::Vileplume,  "Vileplume",  Type::GRASS,    Type::POISON,   75,  80,  85, 100,  50},
    // Paras line
    {SpeciesId::Paras,      "Paras",      Type::BUG,      Type::GRASS,    35,  70,  55,  55,  25},
    {SpeciesId::Parasect,   "Parasect",   Type::BUG,      Type::GRASS,    60,  95,  80,  80,  30},
    // Venonat line
    {SpeciesId::Venonat,    "Venonat",    Type::BUG,      Type::POISON,   60,  55,  50,  40,  45},
    {SpeciesId::Venomoth,   "Venomoth",   Type::BUG,      Type::POISON,   70,  65,  60,  90,  90},
    // Diglett line
    {SpeciesId::Diglett,    "Diglett",    Type::GROUND,   Type::NONE,     10,  55,  25,  45,  95},
    {SpeciesId::Dugtrio,    "Dugtrio",    Type::GROUND,   Type::NONE,     35,  80,  50,  70, 120},
    // Meowth line
    {SpeciesId::Meowth,     "Meowth",     Type::NORMAL,   Type::NONE,     40,  45,  35,  40,  90},
    {SpeciesId::Persian,    "Persian",    Type::NORMAL,   Type::NONE,     65,  70,  60,  65, 115},
    // Psyduck line
    {SpeciesId::Psyduck,    "Psyduck",    Type::WATER,    Type::NONE,     50,  52,  48,  50,  55},
    {SpeciesId::Golduck,    "Golduck",    Type::WATER,    Type::NONE,     80,  82,  78,  80,  85},
    // Mankey line
    {SpeciesId::Mankey,     "Mankey",     Type::FIGHTING, Type::NONE,     40,  80,  35,  35,  70},
    {SpeciesId::Primeape,   "Primeape",   Type::FIGHTING, Type::NONE,     65, 105,  60,  60,  95},
    // Growlithe line
    {SpeciesId::Growlithe,  "Growlithe",  Type::FIRE,     Type::NONE,     55,  70,  45,  50,  60},
    {SpeciesId::Arcanine,   "Arcanine",   Type::FIRE,     Type::NONE,     90, 110,  80,  80,  95},
    // Poliwag line
    {SpeciesId::Poliwag,    "Poliwag",    Type::WATER,    Type::NONE,     40,  50,  40,  40,  90},
    {SpeciesId::Poliwhirl,  "Poliwhirl",  Type::WATER,    Type::NONE,     65,  65,  65,  50,  90},
    {SpeciesId::Poliwrath,  "Poliwrath",  Type::WATER,    Type::FIGHTING, 90,  85,  95,  70,  70},
    // Abra line
    {SpeciesId::Abra,       "Abra",       Type::PSYCHIC,  Type::NONE,     25,  20,  15, 105,  90},
    {SpeciesId::Kadabra,    "Kadabra",    Type::PSYCHIC,  Type::NONE,     40,  35,  30, 120, 105},
    {SpeciesId::Alakazam,   "Alakazam",   Type::PSYCHIC,  Type::NONE,     55,  50,  45, 135, 120},
    // Machop line
    {SpeciesId::Machop,     "Machop",     Type::FIGHTING, Type::NONE,     70,  80,  50,  35,  35},
    {SpeciesId::Machoke,    "Machoke",    Type::FIGHTING, Type::NONE,     80, 100,  70,  50,  45},
    {SpeciesId::Machamp,    "Machamp",    Type::FIGHTING, Type::NONE,     90, 130,  80,  65,  55},
    // Bellsprout line
    {SpeciesId::Bellsprout, "Bellsprout", Type::GRASS,    Type::POISON,   50,  75,  35,  70,  40},
    {SpeciesId::Weepinbell, "Weepinbell", Type::GRASS,    Type::POISON,   65,  90,  50,  85,  55},
    {SpeciesId::Victreebel, "Victreebel", Type::GRASS,    Type::POISON,   80, 105,  65, 100,  70},
    // Tentacool line
    {SpeciesId::Tentacool,  "Tentacool",  Type::WATER,    Type::POISON,   40,  40,  35, 100,  70},
    {SpeciesId::Tentacruel, "Tentacruel", Type::WATER,    Type::POISON,   80,  70,  65, 120, 100},
    // Geodude line
    {SpeciesId::Geodude,    "Geodude",    Type::ROCK,     Type::GROUND,   40,  80, 100,  30,  20},
    {SpeciesId::Graveler,   "Graveler",   Type::ROCK,     Type::GROUND,   55,  95, 115,  45,  35},
    {SpeciesId::Golem,      "Golem",      Type::ROCK,     Type::GROUND,   80, 120, 130,  55,  45},
    // Ponyta line
    {SpeciesId::Ponyta,     "Ponyta",     Type::FIRE,     Type::NONE,     50,  85,  55,  65,  90},
    {SpeciesId::Rapidash,   "Rapidash",   Type::FIRE,     Type::NONE,     65, 100,  70,  80, 105},
    // Slowpoke line
    {SpeciesId::Slowpoke,   "Slowpoke",   Type::WATER,    Type::PSYCHIC,  90,  65,  65,  40,  15},
    {SpeciesId::Slowbro,    "Slowbro",    Type::WATER,    Type::PSYCHIC,  95,  75, 110,  80,  30},
    // Magnemite line
    {SpeciesId::Magnemite,  "Magnemite",  Type::ELECTRIC, Type::NONE,     25,  35,  70,  95,  45},
    {SpeciesId::Magneton,   "Magneton",   Type::ELECTRIC, Type::NONE,     50,  60,  95, 120,  70},
    // Farfetch'd
    {SpeciesId::Farfetchd,  "Farfetchd",  Type::NORMAL,   Type::FLYING,   52,  65,  55,  58,  60},
    // Doduo line
    {SpeciesId::Doduo,      "Doduo",      Type::NORMAL,   Type::FLYING,   35,  85,  45,  35,  75},
    {SpeciesId::Dodrio,     "Dodrio",     Type::NORMAL,   Type::FLYING,   60, 110,  70,  60, 100},
    // Seel line
    {SpeciesId::Seel,       "Seel",       Type::WATER,    Type::NONE,     65,  45,  55,  45,  45},
    {SpeciesId::Dewgong,    "Dewgong",    Type::WATER,    Type::ICE,      90,  70,  80,  70,  70},
    // Grimer line
    {SpeciesId::Grimer,     "Grimer",     Type::POISON,   Type::NONE,     80,  80,  50,  40,  25},
    {SpeciesId::Muk,        "Muk",        Type::POISON,   Type::NONE,    105, 105,  75,  65,  50},
    // Shellder line
    {SpeciesId::Shellder,   "Shellder",   Type::WATER,    Type::NONE,     30,  65, 100,  45,  40},
    {SpeciesId::Cloyster,   "Cloyster",   Type::WATER,    Type::ICE,      50,  95, 180,  85,  70},
    // Gastly line
    {SpeciesId::Gastly,     "Gastly",     Type::GHOST,    Type::POISON,   30,  35,  30, 100,  80},
    {SpeciesId::Haunter,    "Haunter",    Type::GHOST,    Type::POISON,   45,  50,  45, 115,  95},
    {SpeciesId::Gengar,     "Gengar",     Type::GHOST,    Type::POISON,   60,  65,  60, 130, 110},
    // Onix
    {SpeciesId::Onix,       "Onix",       Type::ROCK,     Type::GROUND,   35,  45, 160,  30,  70},
    // Drowzee line
    {SpeciesId::Drowzee,    "Drowzee",    Type::PSYCHIC,  Type::NONE,     60,  48,  45,  90,  42},
    {SpeciesId::Hypno,      "Hypno",      Type::PSYCHIC,  Type::NONE,     85,  73,  70, 115,  67},
    // Krabby line
    {SpeciesId::Krabby,     "Krabby",     Type::WATER,    Type::NONE,     30, 105,  90,  25,  50},
    {SpeciesId::Kingler,    "Kingler",    Type::WATER,    Type::NONE,     55, 130, 115,  50,  75},
    // Voltorb line
    {SpeciesId::Voltorb,    "Voltorb",    Type::ELECTRIC, Type::NONE,     40,  30,  50,  55, 100},
    {SpeciesId::Electrode,  "Electrode",  Type::ELECTRIC, Type::NONE,     60,  50,  70,  80, 140},
    // Exeggcute line
    {SpeciesId::Exeggcute,  "Exeggcute",  Type::GRASS,    Type::PSYCHIC,  60,  40,  80,  60,  40},
    {SpeciesId::Exeggutor,  "Exeggutor",  Type::GRASS,    Type::PSYCHIC,  95,  95,  85, 125,  55},
    // Cubone line
    {SpeciesId::Cubone,     "Cubone",     Type::GROUND,   Type::NONE,     50,  50,  95,  40,  35},
    {SpeciesId::Marowak,    "Marowak",    Type::GROUND,   Type::NONE,     60,  80, 110,  50,  45},
    // Hitmons
    {SpeciesId::Hitmonlee,  "Hitmonlee",  Type::FIGHTING, Type::NONE,     50, 120,  53,  35,  87},
    {SpeciesId::Hitmonchan, "Hitmonchan", Type::FIGHTING, Type::NONE,     50, 105,  79,  35,  76},
    // Lickitung
    {SpeciesId::Lickitung,  "Lickitung",  Type::NORMAL,   Type::NONE,     90,  55,  75,  60,  30},
    // Koffing line
    {SpeciesId::Koffing,    "Koffing",    Type::POISON,   Type::NONE,     40,  65,  95,  60,  35},
    {SpeciesId::Weezing,    "Weezing",    Type::POISON,   Type::NONE,     65,  90, 120,  85,  60},
    // Rhyhorn line
    {SpeciesId::Rhyhorn,    "Rhyhorn",    Type::GROUND,   Type::ROCK,     80,  85,  95,  30,  25},
    {SpeciesId::Rhydon,     "Rhydon",     Type::GROUND,   Type::ROCK,    105, 130, 120,  45,  40},
    // Chansey
    {SpeciesId::Chansey,    "Chansey",    Type::NORMAL,   Type::NONE,    250,   5,   5, 105,  50},
    // Tangela
    {SpeciesId::Tangela,    "Tangela",    Type::GRASS,    Type::NONE,     65,  55, 115, 100,  60},
    // Kangaskhan
    {SpeciesId::Kangaskhan, "Kangaskhan", Type::NORMAL,   Type::NONE,    105,  95,  80,  40,  90},
    // Horsea line
    {SpeciesId::Horsea,     "Horsea",     Type::WATER,    Type::NONE,     30,  40,  70,  70,  60},
    {SpeciesId::Seadra,     "Seadra",     Type::WATER,    Type::NONE,     55,  65,  95,  95,  85},
    // Goldeen line
    {SpeciesId::Goldeen,    "Goldeen",    Type::WATER,    Type::NONE,     45,  67,  60,  50,  63},
    {SpeciesId::Seaking,    "Seaking",    Type::WATER,    Type::NONE,     80,  92,  65,  80,  68},
    // Staryu line
    {SpeciesId::Staryu,     "Staryu",     Type::WATER,    Type::NONE,     30,  45,  55,  70,  85},
    {SpeciesId::Starmie,    "Starmie",    Type::WATER,    Type::PSYCHIC,  60,  75,  85, 100, 115},
    // Mr. Mime
    {SpeciesId::MrMime,     "MrMime",     Type::PSYCHIC,  Type::NONE,     40,  45,  65, 100,  90},
    // Scyther
    {SpeciesId::Scyther,    "Scyther",    Type::BUG,      Type::FLYING,   70, 110,  80,  55, 105},
    // Jynx
    {SpeciesId::Jynx,       "Jynx",       Type::ICE,      Type::PSYCHIC,  65,  50,  35,  95,  95},
    // Electabuzz
    {SpeciesId::Electabuzz, "Electabuzz", Type::ELECTRIC, Type::NONE,     65,  83,  57,  85, 105},
    // Magmar
    {SpeciesId::Magmar,     "Magmar",     Type::FIRE,     Type::NONE,     65,  95,  57,  85,  93},
    // Pinsir
    {SpeciesId::Pinsir,     "Pinsir",     Type::BUG,      Type::NONE,     65, 125, 100,  55,  85},
    // Tauros
    {SpeciesId::Tauros,     "Tauros",     Type::NORMAL,   Type::NONE,     75, 100,  95,  70, 110},
    // Magikarp line
    {SpeciesId::Magikarp,   "Magikarp",   Type::WATER,    Type::NONE,     20,  10,  55,  20,  80},
    {SpeciesId::Gyarados,   "Gyarados",   Type::WATER,    Type::FLYING,   95, 125,  79, 100,  81},
    // Lapras
    {SpeciesId::Lapras,     "Lapras",     Type::WATER,    Type::ICE,     130,  85,  80,  95,  60},
    // Ditto
    {SpeciesId::Ditto,      "Ditto",      Type::NORMAL,   Type::NONE,     48,  48,  48,  48,  48},
    // Eevee line
    {SpeciesId::Eevee,      "Eevee",      Type::NORMAL,   Type::NONE,     55,  55,  50,  65,  55},
    {SpeciesId::Vaporeon,   "Vaporeon",   Type::WATER,    Type::NONE,    130,  65,  60, 110,  65},
    {SpeciesId::Jolteon,    "Jolteon",    Type::ELECTRIC, Type::NONE,     65,  65,  60, 110, 130},
    {SpeciesId::Flareon,    "Flareon",    Type::FIRE,     Type::NONE,     65, 130,  60, 110,  65},
    // Porygon
    {SpeciesId::Porygon,    "Porygon",    Type::NORMAL,   Type::NONE,     65,  60,  70,  75,  40},
    // Fossils
    {SpeciesId::Omanyte,    "Omanyte",    Type::ROCK,     Type::WATER,    35,  40, 100,  90,  35},
    {SpeciesId::Omastar,    "Omastar",    Type::ROCK,     Type::WATER,    70,  60, 125, 115,  55},
    {SpeciesId::Kabuto,     "Kabuto",     Type::ROCK,     Type::WATER,    30,  80,  90,  45,  55},
    {SpeciesId::Kabutops,   "Kabutops",   Type::ROCK,     Type::WATER,    60, 115, 105,  70,  80},
    {SpeciesId::Aerodactyl, "Aerodactyl", Type::ROCK,     Type::FLYING,   80, 105,  65,  60, 130},
    // Snorlax
    {SpeciesId::Snorlax,    "Snorlax",    Type::NORMAL,   Type::NONE,    160, 110,  65,  65,  30},
    // Legendaries
    {SpeciesId::Articuno,   "Articuno",   Type::ICE,      Type::FLYING,   90,  85, 100, 125,  85},
    {SpeciesId::Zapdos,     "Zapdos",     Type::ELECTRIC, Type::FLYING,   90,  90,  85, 125, 100},
    {SpeciesId::Moltres,    "Moltres",    Type::FIRE,     Type::FLYING,   90, 100,  90, 125,  90},
    // Dratini line
    {SpeciesId::Dratini,    "Dratini",    Type::DRAGON,   Type::NONE,     41,  64,  45,  50,  50},
    {SpeciesId::Dragonair,  "Dragonair",  Type::DRAGON,   Type::NONE,     61,  84,  65,  70,  70},
    {SpeciesId::Dragonite,  "Dragonite",  Type::DRAGON,   Type::FLYING,   91, 134,  95, 100,  80},
    // Mewtwo & Mew
    {SpeciesId::Mewtwo,     "Mewtwo",     Type::PSYCHIC,  Type::NONE,    106, 110,  90, 154, 130},
    {SpeciesId::Mew,        "Mew",        Type::PSYCHIC,  Type::NONE,    100, 100, 100, 100, 100},
}};

inline constexpr std::array<MoveSpec, kMoveCount> kMoveTable = {{
    // NORMAL - Physical
    {MoveId::Tackle,        "Tackle",        Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Scratch,       "Scratch",       Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Pound,         "Pound",         Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Cut,           "Cut",           Type::NORMAL,   Category::PHYSICAL,  50,  95, 30, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::ViseGrip,      "Vise Grip",     Type::NORMAL,   Category::PHYSICAL,  55, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Stomp,         "Stomp",         Type::NORMAL,   Category::PHYSICAL,  65, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::HornAttack,    "Horn Attack",   Type::NORMAL,   Category::PHYSICAL,  65, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Headbutt,      "Headbutt",      Type::NORMAL,   Category::PHYSICAL,  70, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Slam,          "Slam",          Type::NORMAL,   Category::PHYSICAL,  80,  75, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::MegaPunch,     "Mega Punch",    Type::NORMAL,   Category::PHYSICAL,  80,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::BodySlam,      "Body Slam",     Type::NORMAL,   Category::PHYSICAL,  85, 100, 15, 0, StatusCondition::PARALYSIS, 30, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Strength,      "Strength",      Type::NORMAL,   Category::PHYSICAL,  80, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::TakeDown,      "Take Down",     Type::NORMAL,   Category::PHYSICAL,  90,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::RECOIL,               StatStage::ATTACK,   0, 0},
    {MoveId::DoubleEdge,    "Double-Edge",   Type::NORMAL,   Category::PHYSICAL, 120, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::RECOIL,               StatStage::ATTACK,   0, 0},
    {MoveId::SkullBash,     "Skull Bash",    Type::NORMAL,   Category::PHYSICAL, 130, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::CHARGE_FIRST,         StatStage::ATTACK,   0, 0},
    {MoveId::MegaKick,      "Mega Kick",     Type::NORMAL,   Category::PHYSICAL, 120,  75,  5, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::PayDay,        "Pay Day",       Type::NORMAL,   Category::PHYSICAL,  40, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::QuickAttack,   "Quick Attack",  Type::NORMAL,   Category::PHYSICAL,  40, 100, 30, 1, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::HyperFang,     "Hyper Fang",    Type::NORMAL,   Category::PHYSICAL,  80,  90, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::DizzyPunch,    "Dizzy Punch",   Type::NORMAL,   Category::PHYSICAL,  70, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::EggBomb,       "Egg Bomb",      Type::NORMAL,   Category::PHYSICAL, 100,  75, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Slash,         "Slash",         Type::NORMAL,   Category::PHYSICAL,  70, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::HIGH_CRIT,            StatStage::ATTACK,   0, 0},
    {MoveId::Barrage,       "Barrage",       Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::CometPunch,    "Comet Punch",   Type::NORMAL,   Category::PHYSICAL,  18,  85, 15, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::DoubleSlap,    "Double Slap",   Type::NORMAL,   Category::PHYSICAL,  15,  85, 10, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::FurySwipes,    "Fury Swipes",   Type::NORMAL,   Category::PHYSICAL,  18,  80, 15, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::SpikeCannon,   "Spike Cannon",  Type::NORMAL,   Category::PHYSICAL,  20, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::Bind,          "Bind",          Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::TRAP,                 StatStage::ATTACK,   0, 0},
    {MoveId::Wrap,          "Wrap",          Type::NORMAL,   Category::PHYSICAL,  15,  90, 20, 0, StatusCondition::NONE,       0, MoveEffect::TRAP,                 StatStage::ATTACK,   0, 0},
    {MoveId::Thrash,        "Thrash",        Type::NORMAL,   Category::PHYSICAL, 120, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::THRASH_LOCK,          StatStage::ATTACK,   0, 0},
    {MoveId::Rage,          "Rage",          Type::NORMAL,   Category::PHYSICAL,  20, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::RAGE,                 StatStage::ATTACK,   0, 0},
    {MoveId::SelfDestruct,  "Self-Destruct", Type::NORMAL,   Category::PHYSICAL, 200, 100,  5, 0, StatusCondition::NONE,       0, MoveEffect::FAINT_USER,           StatStage::ATTACK,   0, 0},
    {MoveId::Explosion,     "Explosion",     Type::NORMAL,   Category::PHYSICAL, 250, 100,  5, 0, StatusCondition::NONE,       0, MoveEffect::FAINT_USER,           StatStage::ATTACK,   0, 0},
    {MoveId::Bide,          "Bide",          Type::NORMAL,   Category::PHYSICAL,   0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::BIDE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Guillotine,    "Guillotine",    Type::NORMAL,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE,       0, MoveEffect::OHKO,                 StatStage::ATTACK,   0, 0},
    {MoveId::HornDrill,     "Horn Drill",    Type::NORMAL,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE,       0, MoveEffect::OHKO,                 StatStage::ATTACK,   0, 0},
    {MoveId::Counter,       "Counter",       Type::FIGHTING, Category::PHYSICAL,   0, 100, 20, -1, StatusCondition::NONE,      0, MoveEffect::COUNTER,              StatStage::ATTACK,   0, 0},
    {MoveId::SuperFang,     "Super Fang",    Type::NORMAL,   Category::PHYSICAL,   0,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_HALF_HP, StatStage::ATTACK,   0, 0},
    {MoveId::Constrict,     "Constrict",     Type::NORMAL,   Category::PHYSICAL,  10, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    // NORMAL - Special
    {MoveId::HyperBeam,     "Hyper Beam",    Type::NORMAL,   Category::SPECIAL,  150,  90,  5, 0, StatusCondition::NONE,       0, MoveEffect::RECHARGE_AFTER,       StatStage::ATTACK,   0, 0},
    {MoveId::Swift,         "Swift",         Type::NORMAL,   Category::SPECIAL,   60,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::TriAttack,     "Tri Attack",    Type::NORMAL,   Category::SPECIAL,   80, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::SonicBoom,     "Sonic Boom",    Type::NORMAL,   Category::SPECIAL,    0,  90, 20, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_CONST,   StatStage::ATTACK,   0, 20},
    {MoveId::NightShade,    "Night Shade",   Type::GHOST,    Category::SPECIAL,    0, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_LEVEL,   StatStage::ATTACK,   0, 0},
    {MoveId::Psywave,       "Psywave",       Type::PSYCHIC,  Category::SPECIAL,    0, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_PSYWAVE, StatStage::ATTACK,   0, 0},
    {MoveId::DragonRage,    "Dragon Rage",   Type::DRAGON,   Category::SPECIAL,    0, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_CONST,   StatStage::ATTACK,   0, 40},
    {MoveId::RazorWind,     "Razor Wind",    Type::NORMAL,   Category::SPECIAL,   80, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::CHARGE_FIRST,         StatStage::ATTACK,   0, 0},
    // STATUS (and Lick)
    {MoveId::Growl,         "Growl",         Type::NORMAL,   Category::STATUS,     0, 100, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ATTACK,  -1, 0},
    {MoveId::TailWhip,      "Tail Whip",     Type::NORMAL,   Category::STATUS,     0, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, -1, 0},
    {MoveId::Leer,          "Leer",          Type::NORMAL,   Category::STATUS,     0, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, -1, 0},
    {MoveId::Screech,       "Screech",       Type::NORMAL,   Category::STATUS,     0,  85, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, -2, 0},
    {MoveId::Harden,        "Harden",        Type::NORMAL,   Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +1, 0},
    {MoveId::DefenseCurl,   "Defense Curl",  Type::NORMAL,   Category::STATUS,     0,   0, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +1, 0},
    {MoveId::Withdraw,      "Withdraw",      Type::WATER,    Category::STATUS,     0,   0, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +1, 0},
    {MoveId::Sharpen,       "Sharpen",       Type::NORMAL,   Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ATTACK,  +1, 0},
    {MoveId::Growth,        "Growth",        Type::NORMAL,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::SPECIAL, +1, 0},
    {MoveId::Meditate,      "Meditate",      Type::PSYCHIC,  Category::STATUS,     0,   0, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ATTACK,  +1, 0},
    {MoveId::SwordsDance,   "Swords Dance",  Type::NORMAL,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ATTACK,  +2, 0},
    {MoveId::Agility,       "Agility",       Type::PSYCHIC,  Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::SPEED,   +2, 0},
    {MoveId::Amnesia,       "Amnesia",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::SPECIAL, +2, 0},
    {MoveId::Barrier,       "Barrier",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +2, 0},
    {MoveId::AcidArmor,     "Acid Armor",    Type::POISON,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +2, 0},
    {MoveId::DoubleTeam,    "Double Team",   Type::NORMAL,   Category::STATUS,     0,   0, 15, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::EVASION, +1, 0},
    {MoveId::Minimize,      "Minimize",      Type::NORMAL,   Category::STATUS,     0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::EVASION, +2, 0},
    {MoveId::FocusEnergy,   "Focus Energy",  Type::NORMAL,   Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::CRIT_RATE, +1, 0},
    {MoveId::SandAttack,    "Sand Attack",   Type::GROUND,   Category::STATUS,     0, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ACCURACY, -1, 0},
    {MoveId::Flash,         "Flash",         Type::NORMAL,   Category::STATUS,     0, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ACCURACY, -1, 0},
    {MoveId::Kinesis,       "Kinesis",       Type::PSYCHIC,  Category::STATUS,     0,  80, 15, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ACCURACY, -1, 0},
    {MoveId::Smokescreen,   "Smokescreen",   Type::NORMAL,   Category::STATUS,     0, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::ACCURACY, -1, 0},
    {MoveId::Roar,          "Roar",          Type::NORMAL,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::NO_OP,                StatStage::ATTACK,   0, 0},
    {MoveId::Whirlwind,     "Whirlwind",     Type::NORMAL,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::NO_OP,                StatStage::ATTACK,   0, 0},
    {MoveId::Disable,       "Disable",       Type::NORMAL,   Category::STATUS,     0, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::DISABLE,              StatStage::ATTACK,   0, 0},
    {MoveId::Supersonic,    "Supersonic",    Type::NORMAL,   Category::STATUS,     0,  55, 20, 0, StatusCondition::NONE,       0, MoveEffect::CONFUSE_TARGET,       StatStage::ATTACK,   0, 0},
    {MoveId::ConfuseRay,    "Confuse Ray",   Type::GHOST,    Category::STATUS,     0, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::CONFUSE_TARGET,       StatStage::ATTACK,   0, 0},
    {MoveId::Sing,          "Sing",          Type::NORMAL,   Category::STATUS,     0,  55, 15, 0, StatusCondition::SLEEP,    100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::Hypnosis,      "Hypnosis",      Type::PSYCHIC,  Category::STATUS,     0,  60, 20, 0, StatusCondition::SLEEP,    100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::LovelyKiss,    "Lovely Kiss",   Type::NORMAL,   Category::STATUS,     0,  75, 10, 0, StatusCondition::SLEEP,    100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::Spore,         "Spore",         Type::GRASS,    Category::STATUS,     0, 100, 15, 0, StatusCondition::SLEEP,    100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::SleepPowder,   "Sleep Powder",  Type::GRASS,    Category::STATUS,     0,  75, 15, 0, StatusCondition::SLEEP,    100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::StunSpore,     "Stun Spore",    Type::GRASS,    Category::STATUS,     0,  75, 30, 0, StatusCondition::PARALYSIS,100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::Glare,         "Glare",         Type::NORMAL,   Category::STATUS,     0, 100, 30, 0, StatusCondition::PARALYSIS,100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::ThunderWave,   "Thunder Wave",  Type::ELECTRIC, Category::STATUS,     0,  90, 20, 0, StatusCondition::PARALYSIS,100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::PoisonGas,     "Poison Gas",    Type::POISON,   Category::STATUS,     0,  90, 40, 0, StatusCondition::POISON,   100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::PoisonPowder,  "Poison Powder", Type::POISON,   Category::STATUS,     0,  75, 35, 0, StatusCondition::POISON,   100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 0},
    {MoveId::Toxic,         "Toxic",         Type::POISON,   Category::STATUS,     0,  90, 10, 0, StatusCondition::POISON,   100, MoveEffect::APPLY_STATUS,         StatStage::ATTACK,   0, 1},
    {MoveId::LeechSeed,     "Leech Seed",    Type::GRASS,    Category::STATUS,     0,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::LEECH_SEED,           StatStage::ATTACK,   0, 0},
    {MoveId::StringShot,    "String Shot",   Type::BUG,      Category::STATUS,     0,  95, 40, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::SPEED,   -1, 0},
    {MoveId::LightScreen,   "Light Screen",  Type::PSYCHIC,  Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::SPECIAL, +2, 0},
    {MoveId::Reflect,       "Reflect",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::STAT_CHANGE,          StatStage::DEFENSE, +2, 0},
    {MoveId::Mist,          "Mist",          Type::ICE,      Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::MIST,                 StatStage::ATTACK,   0, 0},
    {MoveId::Haze,          "Haze",          Type::ICE,      Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::HAZE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Recover,       "Recover",       Type::NORMAL,   Category::STATUS,     0,   0,  5, 0, StatusCondition::NONE,       0, MoveEffect::HEAL_HALF,            StatStage::ATTACK,   0, 0},
    {MoveId::SoftBoiled,    "Soft-Boiled",   Type::NORMAL,   Category::STATUS,     0,   0,  5, 0, StatusCondition::NONE,       0, MoveEffect::HEAL_HALF,            StatStage::ATTACK,   0, 0},
    {MoveId::Rest,          "Rest",          Type::PSYCHIC,  Category::STATUS,     0,   0,  5, 0, StatusCondition::NONE,       0, MoveEffect::REST,                 StatStage::ATTACK,   0, 0},
    {MoveId::Substitute,    "Substitute",    Type::NORMAL,   Category::STATUS,     0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::SUBSTITUTE,           StatStage::ATTACK,   0, 0},
    {MoveId::Mimic,         "Mimic",         Type::NORMAL,   Category::STATUS,     0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::MIMIC,                StatStage::ATTACK,   0, 0},
    {MoveId::Metronome,     "Metronome",     Type::NORMAL,   Category::STATUS,     0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::METRONOME,            StatStage::ATTACK,   0, 0},
    {MoveId::Conversion,    "Conversion",    Type::NORMAL,   Category::STATUS,     0,   0, 30, 0, StatusCondition::NONE,       0, MoveEffect::CONVERSION,           StatStage::ATTACK,   0, 0},
    {MoveId::Transform,     "Transform",     Type::NORMAL,   Category::STATUS,     0,   0, 10, 0, StatusCondition::NONE,       0, MoveEffect::TRANSFORM,            StatStage::ATTACK,   0, 0},
    {MoveId::MirrorMove,    "Mirror Move",   Type::FLYING,   Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::MIRROR_MOVE,          StatStage::ATTACK,   0, 0},
    {MoveId::Teleport,      "Teleport",      Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0, StatusCondition::NONE,       0, MoveEffect::NO_OP,                StatStage::ATTACK,   0, 0},
    {MoveId::Splash,        "Splash",        Type::NORMAL,   Category::STATUS,     0,   0, 40, 0, StatusCondition::NONE,       0, MoveEffect::NO_OP,                StatStage::ATTACK,   0, 0},
    {MoveId::Lick,          "Lick",          Type::GHOST,    Category::PHYSICAL,  30, 100, 30, 0, StatusCondition::PARALYSIS, 30, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    // FIRE
    {MoveId::Ember,         "Ember",         Type::FIRE,     Category::SPECIAL,   40, 100, 25, 0, StatusCondition::BURN,      10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::FirePunch,     "Fire Punch",    Type::FIRE,     Category::PHYSICAL,  75, 100, 15, 0, StatusCondition::BURN,      10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Flamethrower,  "Flamethrower",  Type::FIRE,     Category::SPECIAL,   90, 100, 15, 0, StatusCondition::BURN,      10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::FireBlast,     "Fire Blast",    Type::FIRE,     Category::SPECIAL,  110,  85,  5, 0, StatusCondition::BURN,      10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::FireSpin,      "Fire Spin",     Type::FIRE,     Category::SPECIAL,   35,  85, 15, 0, StatusCondition::NONE,       0, MoveEffect::TRAP,                 StatStage::ATTACK,   0, 0},
    // WATER
    {MoveId::WaterGun,      "Water Gun",     Type::WATER,    Category::SPECIAL,   40, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Bubble,        "Bubble",        Type::WATER,    Category::SPECIAL,   40, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::BubbleBeam,    "Bubble Beam",   Type::WATER,    Category::SPECIAL,   65, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Surf,          "Surf",          Type::WATER,    Category::SPECIAL,   90, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::HydroPump,     "Hydro Pump",    Type::WATER,    Category::SPECIAL,  110,  80,  5, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Waterfall,     "Waterfall",     Type::WATER,    Category::PHYSICAL,  80, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Clamp,         "Clamp",         Type::WATER,    Category::PHYSICAL,  35,  85, 15, 0, StatusCondition::NONE,       0, MoveEffect::TRAP,                 StatStage::ATTACK,   0, 0},
    {MoveId::Crabhammer,    "Crabhammer",    Type::WATER,    Category::PHYSICAL, 100,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::HIGH_CRIT,            StatStage::ATTACK,   0, 0},
    // ELECTRIC
    {MoveId::ThunderShock,  "Thunder Shock", Type::ELECTRIC, Category::SPECIAL,   40, 100, 30, 0, StatusCondition::PARALYSIS, 10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::ThunderPunch,  "Thunder Punch", Type::ELECTRIC, Category::PHYSICAL,  75, 100, 15, 0, StatusCondition::PARALYSIS, 10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Thunderbolt,   "Thunderbolt",   Type::ELECTRIC, Category::SPECIAL,   90, 100, 15, 0, StatusCondition::PARALYSIS, 10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Thunder,       "Thunder",       Type::ELECTRIC, Category::SPECIAL,  110,  70, 10, 0, StatusCondition::PARALYSIS, 10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    // GRASS
    {MoveId::VineWhip,      "Vine Whip",     Type::GRASS,    Category::PHYSICAL,  45, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::RazorLeaf,     "Razor Leaf",    Type::GRASS,    Category::PHYSICAL,  55,  95, 25, 0, StatusCondition::NONE,       0, MoveEffect::HIGH_CRIT,            StatStage::ATTACK,   0, 0},
    {MoveId::Absorb,        "Absorb",        Type::GRASS,    Category::SPECIAL,   20, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::DRAIN,                StatStage::ATTACK,   0, 0},
    {MoveId::MegaDrain,     "Mega Drain",    Type::GRASS,    Category::SPECIAL,   40, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::DRAIN,                StatStage::ATTACK,   0, 0},
    {MoveId::SolarBeam,     "Solar Beam",    Type::GRASS,    Category::SPECIAL,  120, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::CHARGE_FIRST,         StatStage::ATTACK,   0, 0},
    {MoveId::PetalDance,    "Petal Dance",   Type::GRASS,    Category::SPECIAL,  120, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::THRASH_LOCK,          StatStage::ATTACK,   0, 0},
    // ICE
    {MoveId::IcePunch,      "Ice Punch",     Type::ICE,      Category::PHYSICAL,  75, 100, 15, 0, StatusCondition::FREEZE,    10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::IceBeam,       "Ice Beam",      Type::ICE,      Category::SPECIAL,   90, 100, 10, 0, StatusCondition::FREEZE,    10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Blizzard,      "Blizzard",      Type::ICE,      Category::SPECIAL,  110,  70,  5, 0, StatusCondition::FREEZE,    10, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    // FIGHTING
    {MoveId::KarateChop,    "Karate Chop",   Type::FIGHTING, Category::PHYSICAL,  50, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::HIGH_CRIT,            StatStage::ATTACK,   0, 0},
    {MoveId::DoubleKick,    "Double Kick",   Type::FIGHTING, Category::PHYSICAL,  30, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::DOUBLE_HIT,           StatStage::ATTACK,   0, 0},
    {MoveId::LowKick,       "Low Kick",      Type::FIGHTING, Category::PHYSICAL,  50,  90, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::RollingKick,   "Rolling Kick",  Type::FIGHTING, Category::PHYSICAL,  60,  85, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::JumpKick,      "Jump Kick",     Type::FIGHTING, Category::PHYSICAL, 100,  95, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::HighJumpKick,  "High Jump Kick",Type::FIGHTING, Category::PHYSICAL, 130,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::SeismicToss,   "Seismic Toss",  Type::FIGHTING, Category::PHYSICAL,   0, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::FIXED_DAMAGE_LEVEL,   StatStage::ATTACK,   0, 0},
    {MoveId::Submission,    "Submission",    Type::FIGHTING, Category::PHYSICAL,  80,  80, 20, 0, StatusCondition::NONE,       0, MoveEffect::RECOIL,               StatStage::ATTACK,   0, 0},
    // POISON
    {MoveId::PoisonSting,   "Poison Sting",  Type::POISON,   Category::PHYSICAL,  15, 100, 35, 0, StatusCondition::POISON,    30, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Acid,          "Acid",          Type::POISON,   Category::SPECIAL,   40, 100, 30, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Smog,          "Smog",          Type::POISON,   Category::SPECIAL,   30,  70, 20, 0, StatusCondition::POISON,    40, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Sludge,        "Sludge",        Type::POISON,   Category::SPECIAL,   65, 100, 20, 0, StatusCondition::POISON,    30, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Twineedle,     "Twineedle",     Type::BUG,      Category::PHYSICAL,  25, 100, 20, 0, StatusCondition::POISON,    20, MoveEffect::DOUBLE_HIT,           StatStage::ATTACK,   0, 0},
    // GROUND
    {MoveId::Earthquake,    "Earthquake",    Type::GROUND,   Category::PHYSICAL, 100, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Fissure,       "Fissure",       Type::GROUND,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE,       0, MoveEffect::OHKO,                 StatStage::ATTACK,   0, 0},
    {MoveId::Dig,           "Dig",           Type::GROUND,   Category::PHYSICAL,  80, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::TWO_TURN_DIG,         StatStage::ATTACK,   0, 0},
    {MoveId::BoneClub,      "Bone Club",     Type::GROUND,   Category::PHYSICAL,  65,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Bonemerang,    "Bonemerang",    Type::GROUND,   Category::PHYSICAL,  50,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::DOUBLE_HIT,           StatStage::ATTACK,   0, 0},
    // FLYING
    {MoveId::Gust,          "Gust",          Type::FLYING,   Category::SPECIAL,   40, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Peck,          "Peck",          Type::FLYING,   Category::PHYSICAL,  35, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::WingAttack,    "Wing Attack",   Type::FLYING,   Category::PHYSICAL,  60, 100, 35, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::DrillPeck,     "Drill Peck",    Type::FLYING,   Category::PHYSICAL,  80, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Fly,           "Fly",           Type::FLYING,   Category::PHYSICAL,  90,  95, 15, 0, StatusCondition::NONE,       0, MoveEffect::TWO_TURN_FLY,         StatStage::ATTACK,   0, 0},
    {MoveId::SkyAttack,     "Sky Attack",    Type::FLYING,   Category::PHYSICAL, 140,  90,  5, 0, StatusCondition::NONE,       0, MoveEffect::CHARGE_FIRST,         StatStage::ATTACK,   0, 0},
    // PSYCHIC
    {MoveId::Confusion,     "Confusion",     Type::PSYCHIC,  Category::SPECIAL,   50, 100, 25, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Psybeam,       "Psybeam",       Type::PSYCHIC,  Category::SPECIAL,   65, 100, 20, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::Psychic,       "Psychic",       Type::PSYCHIC,  Category::SPECIAL,   90, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::DreamEater,    "Dream Eater",   Type::PSYCHIC,  Category::SPECIAL,  100, 100, 15, 0, StatusCondition::NONE,       0, MoveEffect::DREAM_EATER,          StatStage::ATTACK,   0, 0},
    // BUG
    {MoveId::LeechLife,     "Leech Life",    Type::BUG,      Category::PHYSICAL,  80, 100, 10, 0, StatusCondition::NONE,       0, MoveEffect::DRAIN,                StatStage::ATTACK,   0, 0},
    {MoveId::PinMissile,    "Pin Missile",   Type::BUG,      Category::PHYSICAL,  25,  95, 20, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    {MoveId::FuryAttack,    "Fury Attack",   Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE,       0, MoveEffect::MULTI_HIT,            StatStage::ATTACK,   0, 0},
    // ROCK
    {MoveId::RockThrow,     "Rock Throw",    Type::ROCK,     Category::PHYSICAL,  50,  90, 15, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    {MoveId::RockSlide,     "Rock Slide",    Type::ROCK,     Category::PHYSICAL,  75,  90, 10, 0, StatusCondition::NONE,       0, MoveEffect::NONE,                 StatStage::ATTACK,   0, 0},
    // MISC
    {MoveId::Struggle,      "Struggle",      Type::NORMAL,   Category::PHYSICAL,  50,   0,  0, 0, StatusCondition::NONE,       0, MoveEffect::RECOIL,               StatStage::ATTACK,   0, 0},
}};

inline constexpr auto kSortedSpeciesNames =
    detail::buildSortedNameIndex<SpeciesSpec, SpeciesId, kSpeciesCount>(kSpeciesTable);
inline constexpr auto kSortedMoveNames =
    detail::buildSortedNameIndex<MoveSpec, MoveId, kMoveCount>(kMoveTable);

namespace detail {

constexpr bool validateSpeciesTable() noexcept {
    for (std::size_t i = 0; i < kSpeciesCount; ++i) {
        if (static_cast<std::size_t>(kSpeciesTable[i].id) != i) return false;
        if (kSpeciesTable[i].type1 == Type::NONE) return false;
        if (kSpeciesTable[i].type1 == kSpeciesTable[i].type2) return false;
    }
    for (std::size_t i = 1; i < kSpeciesCount; ++i) {
        if (!svLess(kSortedSpeciesNames[i - 1].name, kSortedSpeciesNames[i].name)) return false;
    }
    return true;
}

constexpr bool validateMoveTable() noexcept {
    for (std::size_t i = 0; i < kMoveCount; ++i) {
        if (static_cast<std::size_t>(kMoveTable[i].id) != i) return false;
    }
    for (std::size_t i = 1; i < kMoveCount; ++i) {
        if (!svLess(kSortedMoveNames[i - 1].name, kSortedMoveNames[i].name)) return false;
    }
    return true;
}

}

static_assert(detail::validateSpeciesTable(), "Species table IDs, types, or sorted index invalid");
static_assert(detail::validateMoveTable(), "Move table IDs or sorted index invalid");

constexpr const SpeciesSpec& getSpeciesSpec(SpeciesId id) noexcept {
    const auto idx = static_cast<std::size_t>(id);
    return kSpeciesTable[idx < kSpeciesCount ? idx : 0];
}

inline const MoveSpec& getMoveSpec(MoveId id) noexcept {
    const auto idx = static_cast<std::size_t>(id);
    return kMoveTable[idx < kMoveCount ? idx : 0];
}

constexpr std::optional<SpeciesId> findSpeciesByName(std::string_view name) noexcept {
    return detail::binarySearchName(kSortedSpeciesNames, name);
}

constexpr std::optional<MoveId> findMoveByName(std::string_view name) noexcept {
    return detail::binarySearchName(kSortedMoveNames, name);
}

class Pokedex {
public:
    static Pokemon getSpecies(SpeciesId id, uint8_t level = 50) noexcept;
    static Pokemon getSpecies(std::string_view name, uint8_t level = 50);
};

class MoveDatabase {
public:
    static constexpr Move getMove(MoveId id) noexcept {
        const auto idx = static_cast<std::size_t>(id);
        const auto& spec = kMoveTable[idx < kMoveCount ? idx : 0];
        return Move(spec.id, spec.maxPP);
    }

    static Move getMove(std::string_view name);
};

}
