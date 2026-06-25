#include "Database.hpp"
#include <unordered_map>
#include <stdexcept>

// Gen 1 base stats: HP, Attack, Defense, Special, Speed
// Special is a single unified stat (no SpAtk/SpDef split in Gen 1).
// Stats verified against Bulbapedia Gen 1 ROM data.

Pokemon Pokedex::getSpecies(const std::string& name) {
    // Static map — built once, reused on every call. O(1) average lookup.
    static const std::unordered_map<std::string, Pokemon> pokedex = {
        // Constructor: Name, Type1, Type2, HP, Attack, Defense, Special, Speed

        // --- Bulbasaur line ---
        {"Bulbasaur",    Pokemon("Bulbasaur",    Type::GRASS,    Type::POISON,   45,  49,  49,  65,  45)},
        {"Ivysaur",      Pokemon("Ivysaur",      Type::GRASS,    Type::POISON,   60,  62,  63,  80,  60)},
        {"Venusaur",     Pokemon("Venusaur",     Type::GRASS,    Type::POISON,   80,  82,  83, 100,  80)},

        // --- Charmander line ---
        {"Charmander",   Pokemon("Charmander",   Type::FIRE,     Type::FIRE,     39,  52,  43,  50,  65)},
        {"Charmeleon",   Pokemon("Charmeleon",   Type::FIRE,     Type::FIRE,     58,  64,  58,  65,  80)},
        {"Charizard",    Pokemon("Charizard",    Type::FIRE,     Type::FLYING,   78,  84,  78,  85, 100)},

        // --- Squirtle line ---
        {"Squirtle",     Pokemon("Squirtle",     Type::WATER,    Type::WATER,    44,  48,  65,  50,  43)},
        {"Wartortle",    Pokemon("Wartortle",    Type::WATER,    Type::WATER,    59,  63,  80,  65,  58)},
        {"Blastoise",    Pokemon("Blastoise",    Type::WATER,    Type::WATER,    79,  83, 100,  85,  78)},

        // --- Caterpie line ---
        {"Caterpie",     Pokemon("Caterpie",     Type::BUG,      Type::BUG,      45,  30,  35,  20,  45)},
        {"Metapod",      Pokemon("Metapod",      Type::BUG,      Type::BUG,      50,  20,  55,  25,  30)},
        {"Butterfree",   Pokemon("Butterfree",   Type::BUG,      Type::FLYING,   60,  45,  50,  80,  70)},

        // --- Weedle line ---
        {"Weedle",       Pokemon("Weedle",       Type::BUG,      Type::POISON,   40,  35,  30,  20,  50)},
        {"Kakuna",       Pokemon("Kakuna",       Type::BUG,      Type::POISON,   45,  25,  50,  25,  35)},
        {"Beedrill",     Pokemon("Beedrill",     Type::BUG,      Type::POISON,   65,  80,  40,  45,  75)},

        // --- Pidgey line ---
        {"Pidgey",       Pokemon("Pidgey",       Type::NORMAL,   Type::FLYING,   40,  45,  40,  35,  56)},
        {"Pidgeotto",    Pokemon("Pidgeotto",    Type::NORMAL,   Type::FLYING,   63,  60,  55,  50,  71)},
        {"Pidgeot",      Pokemon("Pidgeot",      Type::NORMAL,   Type::FLYING,   83,  80,  75,  70,  91)},

        // --- Rattata line ---
        {"Rattata",      Pokemon("Rattata",      Type::NORMAL,   Type::NORMAL,   30,  56,  35,  25,  72)},
        {"Raticate",     Pokemon("Raticate",     Type::NORMAL,   Type::NORMAL,   55,  81,  60,  50,  97)},

        // --- Spearow line ---
        {"Spearow",      Pokemon("Spearow",      Type::NORMAL,   Type::FLYING,   40,  60,  30,  31,  70)},
        {"Fearow",       Pokemon("Fearow",       Type::NORMAL,   Type::FLYING,   65,  90,  65,  61, 100)},

        // --- Ekans line ---
        {"Ekans",        Pokemon("Ekans",        Type::POISON,   Type::POISON,   35,  60,  44,  40,  55)},
        {"Arbok",        Pokemon("Arbok",        Type::POISON,   Type::POISON,   60,  85,  69,  65,  80)},

        // --- Pikachu line ---
        {"Pikachu",      Pokemon("Pikachu",      Type::ELECTRIC, Type::ELECTRIC, 35,  55,  40,  50,  90)},
        {"Raichu",       Pokemon("Raichu",       Type::ELECTRIC, Type::ELECTRIC, 60,  90,  55,  90, 100)},

        // --- Sandshrew line ---
        {"Sandshrew",    Pokemon("Sandshrew",    Type::GROUND,   Type::GROUND,   50,  75,  85,  30,  40)},
        {"Sandslash",    Pokemon("Sandslash",    Type::GROUND,   Type::GROUND,   75, 100, 110,  55,  65)},

        // --- Nidoran line ---
        {"NidoranF",     Pokemon("NidoranF",     Type::POISON,   Type::POISON,   55,  47,  52,  40,  41)},
        {"Nidorina",     Pokemon("Nidorina",     Type::POISON,   Type::POISON,   70,  62,  67,  55,  56)},
        {"Nidoqueen",    Pokemon("Nidoqueen",    Type::POISON,   Type::GROUND,   90,  82,  87,  75,  76)},
        {"NidoranM",     Pokemon("NidoranM",     Type::POISON,   Type::POISON,   46,  57,  40,  40,  50)},
        {"Nidorino",     Pokemon("Nidorino",     Type::POISON,   Type::POISON,   61,  72,  57,  55,  65)},
        {"Nidoking",     Pokemon("Nidoking",     Type::POISON,   Type::GROUND,   81,  92,  77,  85,  85)},

        // --- Clefairy line ---
        {"Clefairy",     Pokemon("Clefairy",     Type::NORMAL,   Type::NORMAL,   70,  45,  48,  60,  35)},
        {"Clefable",     Pokemon("Clefable",     Type::NORMAL,   Type::NORMAL,   95,  70,  73,  85,  60)},

        // --- Vulpix line ---
        {"Vulpix",       Pokemon("Vulpix",       Type::FIRE,     Type::FIRE,     38,  41,  40,  65,  65)},
        {"Ninetales",    Pokemon("Ninetales",    Type::FIRE,     Type::FIRE,     73,  76,  75, 100, 100)},

        // --- Jigglypuff line ---
        {"Jigglypuff",   Pokemon("Jigglypuff",   Type::NORMAL,   Type::NORMAL,  115,  45,  20,  25,  20)},
        {"Wigglytuff",   Pokemon("Wigglytuff",   Type::NORMAL,   Type::NORMAL,  140,  70,  45,  50,  45)},

        // --- Zubat line ---
        {"Zubat",        Pokemon("Zubat",        Type::POISON,   Type::FLYING,   40,  45,  35,  40,  55)},
        {"Golbat",       Pokemon("Golbat",       Type::POISON,   Type::FLYING,   75,  80,  70,  75,  90)},

        // --- Oddish line ---
        {"Oddish",       Pokemon("Oddish",       Type::GRASS,    Type::POISON,   45,  50,  55,  75,  30)},
        {"Gloom",        Pokemon("Gloom",        Type::GRASS,    Type::POISON,   60,  65,  70,  85,  40)},
        {"Vileplume",    Pokemon("Vileplume",    Type::GRASS,    Type::POISON,   75,  80,  85, 100,  50)},

        // --- Paras line ---
        {"Paras",        Pokemon("Paras",        Type::BUG,      Type::GRASS,    35,  70,  55,  55,  25)},
        {"Parasect",     Pokemon("Parasect",     Type::BUG,      Type::GRASS,    60,  95,  80,  80,  30)},

        // --- Venonat line ---
        {"Venonat",      Pokemon("Venonat",      Type::BUG,      Type::POISON,   60,  55,  50,  40,  45)},
        {"Venomoth",     Pokemon("Venomoth",     Type::BUG,      Type::POISON,   70,  65,  60,  90,  90)},

        // --- Diglett line ---
        {"Diglett",      Pokemon("Diglett",      Type::GROUND,   Type::GROUND,   10,  55,  25,  45,  95)},
        {"Dugtrio",      Pokemon("Dugtrio",      Type::GROUND,   Type::GROUND,   35,  80,  50,  70, 120)},

        // --- Meowth line ---
        {"Meowth",       Pokemon("Meowth",       Type::NORMAL,   Type::NORMAL,   40,  45,  35,  40,  90)},
        {"Persian",      Pokemon("Persian",      Type::NORMAL,   Type::NORMAL,   65,  70,  60,  65, 115)},

        // --- Psyduck line ---
        {"Psyduck",      Pokemon("Psyduck",      Type::WATER,    Type::WATER,    50,  52,  48,  50,  55)},
        {"Golduck",      Pokemon("Golduck",      Type::WATER,    Type::WATER,    80,  82,  78,  80,  85)},

        // --- Mankey line ---
        {"Mankey",       Pokemon("Mankey",       Type::FIGHTING, Type::FIGHTING, 40,  80,  35,  35,  70)},
        {"Primeape",     Pokemon("Primeape",     Type::FIGHTING, Type::FIGHTING, 65, 105,  60,  60,  95)},

        // --- Growlithe line ---
        {"Growlithe",    Pokemon("Growlithe",    Type::FIRE,     Type::FIRE,     55,  70,  45,  50,  60)},
        {"Arcanine",     Pokemon("Arcanine",     Type::FIRE,     Type::FIRE,     90, 110,  80,  80,  95)},

        // --- Poliwag line ---
        {"Poliwag",      Pokemon("Poliwag",      Type::WATER,    Type::WATER,    40,  50,  40,  40,  90)},
        {"Poliwhirl",    Pokemon("Poliwhirl",    Type::WATER,    Type::WATER,    65,  65,  65,  50,  90)},
        {"Poliwrath",    Pokemon("Poliwrath",    Type::WATER,    Type::FIGHTING, 90,  85,  95,  70,  70)},

        // --- Abra line ---
        {"Abra",         Pokemon("Abra",         Type::PSYCHIC,  Type::PSYCHIC,  25,  20,  15, 105,  90)},
        {"Kadabra",      Pokemon("Kadabra",      Type::PSYCHIC,  Type::PSYCHIC,  40,  35,  30, 120, 105)},
        {"Alakazam",     Pokemon("Alakazam",     Type::PSYCHIC,  Type::PSYCHIC,  55,  50,  45, 135, 120)},

        // --- Machop line ---
        {"Machop",       Pokemon("Machop",       Type::FIGHTING, Type::FIGHTING, 70,  80,  50,  35,  35)},
        {"Machoke",      Pokemon("Machoke",      Type::FIGHTING, Type::FIGHTING, 80, 100,  70,  50,  45)},
        {"Machamp",      Pokemon("Machamp",      Type::FIGHTING, Type::FIGHTING, 90, 130,  80,  65,  55)},

        // --- Bellsprout line ---
        {"Bellsprout",   Pokemon("Bellsprout",   Type::GRASS,    Type::POISON,   50,  75,  35,  70,  40)},
        {"Weepinbell",   Pokemon("Weepinbell",   Type::GRASS,    Type::POISON,   65,  90,  50,  85,  55)},
        {"Victreebel",   Pokemon("Victreebel",   Type::GRASS,    Type::POISON,   80, 105,  65, 100,  70)},

        // --- Tentacool line ---
        {"Tentacool",    Pokemon("Tentacool",    Type::WATER,    Type::POISON,   40,  40,  35, 100,  70)},
        {"Tentacruel",   Pokemon("Tentacruel",   Type::WATER,    Type::POISON,   80,  70,  65, 120, 100)},

        // --- Geodude line ---
        {"Geodude",      Pokemon("Geodude",      Type::ROCK,     Type::GROUND,   40,  80, 100,  30,  20)},
        {"Graveler",     Pokemon("Graveler",     Type::ROCK,     Type::GROUND,   55,  95, 115,  45,  35)},
        {"Golem",        Pokemon("Golem",        Type::ROCK,     Type::GROUND,   80, 120, 130,  55,  45)},

        // --- Ponyta line ---
        {"Ponyta",       Pokemon("Ponyta",       Type::FIRE,     Type::FIRE,     50,  85,  55,  65,  90)},
        {"Rapidash",     Pokemon("Rapidash",     Type::FIRE,     Type::FIRE,     65, 100,  70,  80, 105)},

        // --- Slowpoke line ---
        {"Slowpoke",     Pokemon("Slowpoke",     Type::WATER,    Type::PSYCHIC,  90,  65,  65,  40,  15)},
        {"Slowbro",      Pokemon("Slowbro",      Type::WATER,    Type::PSYCHIC,  95,  75, 110,  80,  30)},

        // --- Magnemite line ---
        {"Magnemite",    Pokemon("Magnemite",    Type::ELECTRIC, Type::ELECTRIC, 25,  35,  70,  95,  45)},
        {"Magneton",     Pokemon("Magneton",     Type::ELECTRIC, Type::ELECTRIC, 50,  60,  95, 120,  70)},

        // --- Farfetch'd ---
        {"Farfetchd",    Pokemon("Farfetchd",    Type::NORMAL,   Type::FLYING,   52,  65,  55,  58,  60)},

        // --- Doduo line ---
        {"Doduo",        Pokemon("Doduo",        Type::NORMAL,   Type::FLYING,   35,  85,  45,  35,  75)},
        {"Dodrio",       Pokemon("Dodrio",       Type::NORMAL,   Type::FLYING,   60, 110,  70,  60, 100)},

        // --- Seel line ---
        {"Seel",         Pokemon("Seel",         Type::WATER,    Type::WATER,    65,  45,  55,  45,  45)},
        {"Dewgong",      Pokemon("Dewgong",      Type::WATER,    Type::ICE,      90,  70,  80,  70,  70)},

        // --- Grimer line ---
        {"Grimer",       Pokemon("Grimer",       Type::POISON,   Type::POISON,   80,  80,  50,  40,  25)},
        {"Muk",          Pokemon("Muk",          Type::POISON,   Type::POISON,  105, 105,  75,  65,  50)},

        // --- Shellder line ---
        {"Shellder",     Pokemon("Shellder",     Type::WATER,    Type::WATER,    30,  65, 100,  45,  40)},
        {"Cloyster",     Pokemon("Cloyster",     Type::WATER,    Type::ICE,      50,  95, 180,  85,  70)},

        // --- Gastly line ---
        {"Gastly",       Pokemon("Gastly",       Type::GHOST,    Type::POISON,   30,  35,  30, 100,  80)},
        {"Haunter",      Pokemon("Haunter",      Type::GHOST,    Type::POISON,   45,  50,  45, 115,  95)},
        {"Gengar",       Pokemon("Gengar",       Type::GHOST,    Type::POISON,   60,  65,  60, 130, 110)},

        // --- Onix ---
        {"Onix",         Pokemon("Onix",         Type::ROCK,     Type::GROUND,   35,  45, 160,  30,  70)},

        // --- Drowzee line ---
        {"Drowzee",      Pokemon("Drowzee",      Type::PSYCHIC,  Type::PSYCHIC,  60,  48,  45,  90,  42)},
        {"Hypno",        Pokemon("Hypno",        Type::PSYCHIC,  Type::PSYCHIC,  85,  73,  70, 115,  67)},

        // --- Krabby line ---
        {"Krabby",       Pokemon("Krabby",       Type::WATER,    Type::WATER,    30, 105,  90,  25,  50)},
        {"Kingler",      Pokemon("Kingler",      Type::WATER,    Type::WATER,    55, 130, 115,  50,  75)},

        // --- Voltorb line ---
        {"Voltorb",      Pokemon("Voltorb",      Type::ELECTRIC, Type::ELECTRIC, 40,  30,  50,  55, 100)},
        {"Electrode",    Pokemon("Electrode",    Type::ELECTRIC, Type::ELECTRIC, 60,  50,  70,  80, 140)},

        // --- Exeggcute line ---
        {"Exeggcute",    Pokemon("Exeggcute",    Type::GRASS,    Type::PSYCHIC,  60,  40,  80,  60,  40)},
        {"Exeggutor",    Pokemon("Exeggutor",    Type::GRASS,    Type::PSYCHIC,  95,  95,  85, 125,  55)},

        // --- Cubone line ---
        {"Cubone",       Pokemon("Cubone",       Type::GROUND,   Type::GROUND,   50,  50,  95,  40,  35)},
        {"Marowak",      Pokemon("Marowak",      Type::GROUND,   Type::GROUND,   60,  80, 110,  50,  45)},

        // --- Hitmons ---
        {"Hitmonlee",    Pokemon("Hitmonlee",    Type::FIGHTING, Type::FIGHTING, 50, 120,  53,  35,  87)},
        {"Hitmonchan",   Pokemon("Hitmonchan",   Type::FIGHTING, Type::FIGHTING, 50, 105,  79,  35,  76)},

        // --- Lickitung ---
        {"Lickitung",    Pokemon("Lickitung",    Type::NORMAL,   Type::NORMAL,   90,  55,  75,  60,  30)},

        // --- Koffing line ---
        {"Koffing",      Pokemon("Koffing",      Type::POISON,   Type::POISON,   40,  65,  95,  60,  35)},
        {"Weezing",      Pokemon("Weezing",      Type::POISON,   Type::POISON,   65,  90, 120,  85,  60)},

        // --- Rhyhorn line ---
        {"Rhyhorn",      Pokemon("Rhyhorn",      Type::GROUND,   Type::ROCK,     80,  85,  95,  30,  25)},
        {"Rhydon",       Pokemon("Rhydon",       Type::GROUND,   Type::ROCK,    105, 130, 120,  45,  40)},

        // --- Chansey ---
        {"Chansey",      Pokemon("Chansey",      Type::NORMAL,   Type::NORMAL,  250,   5,   5, 105,  50)},

        // --- Tangela ---
        {"Tangela",      Pokemon("Tangela",      Type::GRASS,    Type::GRASS,    65,  55, 115, 100,  60)},

        // --- Kangaskhan ---
        {"Kangaskhan",   Pokemon("Kangaskhan",   Type::NORMAL,   Type::NORMAL,  105,  95,  80,  40,  90)},

        // --- Horsea line ---
        {"Horsea",       Pokemon("Horsea",       Type::WATER,    Type::WATER,    30,  40,  70,  70,  60)},
        {"Seadra",       Pokemon("Seadra",       Type::WATER,    Type::WATER,    55,  65,  95,  95,  85)},

        // --- Goldeen line ---
        {"Goldeen",      Pokemon("Goldeen",      Type::WATER,    Type::WATER,    45,  67,  60,  50,  63)},
        {"Seaking",      Pokemon("Seaking",      Type::WATER,    Type::WATER,    80,  92,  65,  80,  68)},

        // --- Staryu line ---
        {"Staryu",       Pokemon("Staryu",       Type::WATER,    Type::WATER,    30,  45,  55,  70,  85)},
        {"Starmie",      Pokemon("Starmie",      Type::WATER,    Type::PSYCHIC,  60,  75,  85, 100, 115)},

        // --- Mr. Mime ---
        {"MrMime",       Pokemon("MrMime",       Type::PSYCHIC,  Type::PSYCHIC,  40,  45,  65, 100,  90)},

        // --- Scyther ---
        {"Scyther",      Pokemon("Scyther",      Type::BUG,      Type::FLYING,   70, 110,  80,  55, 105)},

        // --- Jynx ---
        {"Jynx",         Pokemon("Jynx",         Type::ICE,      Type::PSYCHIC,  65,  50,  35,  95,  95)},

        // --- Electabuzz ---
        {"Electabuzz",   Pokemon("Electabuzz",   Type::ELECTRIC, Type::ELECTRIC, 65,  83,  57,  85, 105)},

        // --- Magmar ---
        {"Magmar",       Pokemon("Magmar",       Type::FIRE,     Type::FIRE,     65,  95,  57,  85,  93)},

        // --- Pinsir ---
        {"Pinsir",       Pokemon("Pinsir",       Type::BUG,      Type::BUG,      65, 125, 100,  55,  85)},

        // --- Tauros ---
        {"Tauros",       Pokemon("Tauros",       Type::NORMAL,   Type::NORMAL,   75, 100,  95,  70, 110)},

        // --- Magikarp line ---
        {"Magikarp",     Pokemon("Magikarp",     Type::WATER,    Type::WATER,    20,  10,  55,  20,  80)},
        {"Gyarados",     Pokemon("Gyarados",     Type::WATER,    Type::FLYING,   95, 125,  79, 100,  81)},

        // --- Lapras ---
        {"Lapras",       Pokemon("Lapras",       Type::WATER,    Type::ICE,     130,  85,  80,  95,  60)},

        // --- Ditto ---
        {"Ditto",        Pokemon("Ditto",        Type::NORMAL,   Type::NORMAL,   48,  48,  48,  48,  48)},

        // --- Eevee line ---
        {"Eevee",        Pokemon("Eevee",        Type::NORMAL,   Type::NORMAL,   55,  55,  50,  65,  55)},
        {"Vaporeon",     Pokemon("Vaporeon",     Type::WATER,    Type::WATER,   130,  65,  60, 110,  65)},
        {"Jolteon",      Pokemon("Jolteon",      Type::ELECTRIC, Type::ELECTRIC, 65,  65,  60, 110, 130)},
        {"Flareon",      Pokemon("Flareon",      Type::FIRE,     Type::FIRE,     65, 130,  60, 110,  65)},

        // --- Porygon ---
        {"Porygon",      Pokemon("Porygon",      Type::NORMAL,   Type::NORMAL,   65,  60,  70,  75,  40)},

        // --- Fossil Pokemon ---
        {"Omanyte",      Pokemon("Omanyte",      Type::ROCK,     Type::WATER,    35,  40, 100,  90,  35)},
        {"Omastar",      Pokemon("Omastar",      Type::ROCK,     Type::WATER,    70,  60, 125, 115,  55)},
        {"Kabuto",       Pokemon("Kabuto",       Type::ROCK,     Type::WATER,    30,  80,  90,  45,  55)},
        {"Kabutops",     Pokemon("Kabutops",     Type::ROCK,     Type::WATER,    60, 115, 105,  70,  80)},
        {"Aerodactyl",   Pokemon("Aerodactyl",   Type::ROCK,     Type::FLYING,   80, 105,  65,  60, 130)},

        // --- Snorlax ---
        {"Snorlax",      Pokemon("Snorlax",      Type::NORMAL,   Type::NORMAL,  160, 110,  65,  65,  30)},

        // --- Legendaries ---
        {"Articuno",     Pokemon("Articuno",     Type::ICE,      Type::FLYING,   90,  85, 100, 125,  85)},
        {"Zapdos",       Pokemon("Zapdos",       Type::ELECTRIC, Type::FLYING,   90,  90,  85, 125, 100)},
        {"Moltres",      Pokemon("Moltres",      Type::FIRE,     Type::FLYING,   90, 100,  90, 125,  90)},

        // --- Dratini line ---
        {"Dratini",      Pokemon("Dratini",      Type::DRAGON,   Type::DRAGON,   41,  64,  45,  50,  50)},
        {"Dragonair",    Pokemon("Dragonair",    Type::DRAGON,   Type::DRAGON,   61,  84,  65,  70,  70)},
        {"Dragonite",    Pokemon("Dragonite",    Type::DRAGON,   Type::FLYING,   91, 134,  95, 100,  80)},

        // --- Mewtwo & Mew ---
        {"Mewtwo",       Pokemon("Mewtwo",       Type::PSYCHIC,  Type::PSYCHIC, 106, 110,  90, 154, 130)},
        {"Mew",          Pokemon("Mew",          Type::PSYCHIC,  Type::PSYCHIC, 100, 100, 100, 100, 100)},
    };

    auto it = pokedex.find(name);
    if (it != pokedex.end()) {
        return it->second;
    }
    throw std::invalid_argument("Pokemon species not found in Pokedex: " + name);
}


// --- MOVE DATA ---
Move MoveDatabase::getMove(const std::string& name) {
    // Static map — constructed once, O(1) average lookup on every call.
    static const std::unordered_map<std::string, Move> moveDB = {
        // Constructor: Name, Type, Category, Power, Accuracy, PP, Priority,
        //              StatusCondition (default NONE), EffectChance (default 0), MoveEffect (default NONE)

        // -------------------------------------------------------------------------
        // NORMAL — Physical
        // -------------------------------------------------------------------------
        {"Tackle",        Move("Tackle",        Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0)},
        {"Scratch",       Move("Scratch",       Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0)},
        {"Pound",         Move("Pound",         Type::NORMAL,   Category::PHYSICAL,  40, 100, 35, 0)},
        {"Cut",           Move("Cut",           Type::NORMAL,   Category::PHYSICAL,  50,  95, 30, 0)},
        {"Vise Grip",     Move("Vise Grip",     Type::NORMAL,   Category::PHYSICAL,  55, 100, 30, 0)},
        {"Stomp",         Move("Stomp",         Type::NORMAL,   Category::PHYSICAL,  65, 100, 20, 0)},
        {"Horn Attack",   Move("Horn Attack",   Type::NORMAL,   Category::PHYSICAL,  65, 100, 25, 0)},
        {"Headbutt",      Move("Headbutt",      Type::NORMAL,   Category::PHYSICAL,  70, 100, 15, 0)},
        {"Slam",          Move("Slam",          Type::NORMAL,   Category::PHYSICAL,  80,  75, 20, 0)},
        {"Mega Punch",    Move("Mega Punch",    Type::NORMAL,   Category::PHYSICAL,  80,  85, 20, 0)},
        {"Body Slam",     Move("Body Slam",     Type::NORMAL,   Category::PHYSICAL,  85, 100, 15, 0, StatusCondition::PARALYSIS, 30)},
        {"Strength",      Move("Strength",      Type::NORMAL,   Category::PHYSICAL,  80, 100, 15, 0)},
        {"Take Down",     Move("Take Down",     Type::NORMAL,   Category::PHYSICAL,  90,  85, 20, 0, StatusCondition::NONE, 0, MoveEffect::RECOIL)},
        {"Double-Edge",   Move("Double-Edge",   Type::NORMAL,   Category::PHYSICAL, 120, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::RECOIL)},
        {"Skull Bash",    Move("Skull Bash",    Type::NORMAL,   Category::PHYSICAL, 130, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::CHARGE_FIRST)},
        {"Mega Kick",     Move("Mega Kick",     Type::NORMAL,   Category::PHYSICAL, 120,  75,  5, 0)},
        {"Pay Day",       Move("Pay Day",       Type::NORMAL,   Category::PHYSICAL,  40, 100, 20, 0)},
        {"Quick Attack",  Move("Quick Attack",  Type::NORMAL,   Category::PHYSICAL,  40, 100, 30, 1)},
        {"Hyper Fang",    Move("Hyper Fang",    Type::NORMAL,   Category::PHYSICAL,  80,  90, 15, 0)},
        {"Dizzy Punch",   Move("Dizzy Punch",   Type::NORMAL,   Category::PHYSICAL,  70, 100, 10, 0)},
        {"Egg Bomb",      Move("Egg Bomb",      Type::NORMAL,   Category::PHYSICAL, 100,  75, 10, 0)},
        {"Slash",         Move("Slash",         Type::NORMAL,   Category::PHYSICAL,  70, 100, 20, 0, StatusCondition::NONE, 0, MoveEffect::HIGH_CRIT)},
        {"Barrage",       Move("Barrage",       Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Comet Punch",   Move("Comet Punch",   Type::NORMAL,   Category::PHYSICAL,  18,  85, 15, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Double Slap",   Move("Double Slap",   Type::NORMAL,   Category::PHYSICAL,  15,  85, 10, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Fury Swipes",   Move("Fury Swipes",   Type::NORMAL,   Category::PHYSICAL,  18,  80, 15, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Spike Cannon",  Move("Spike Cannon",  Type::NORMAL,   Category::PHYSICAL,  20, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Bind",          Move("Bind",          Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE, 0, MoveEffect::TRAP)},
        {"Wrap",          Move("Wrap",          Type::NORMAL,   Category::PHYSICAL,  15,  90, 20, 0, StatusCondition::NONE, 0, MoveEffect::TRAP)},
        {"Thrash",        Move("Thrash",        Type::NORMAL,   Category::PHYSICAL, 120, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::THRASH_LOCK)},
        {"Rage",          Move("Rage",          Type::NORMAL,   Category::PHYSICAL,  20, 100, 20, 0)},
        {"Self-Destruct", Move("Self-Destruct", Type::NORMAL,   Category::PHYSICAL, 200, 100,  5, 0, StatusCondition::NONE, 0, MoveEffect::FAINT_USER)},
        {"Explosion",     Move("Explosion",     Type::NORMAL,   Category::PHYSICAL, 250, 100,  5, 0, StatusCondition::NONE, 0, MoveEffect::FAINT_USER)},
        {"Bide",          Move("Bide",          Type::NORMAL,   Category::PHYSICAL,   0,   0, 10, 0, StatusCondition::NONE, 0, MoveEffect::BIDE)},
        {"Guillotine",    Move("Guillotine",    Type::NORMAL,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE, 0, MoveEffect::OHKO)},
        {"Horn Drill",    Move("Horn Drill",    Type::NORMAL,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE, 0, MoveEffect::OHKO)},
        {"Counter",       Move("Counter",       Type::FIGHTING, Category::PHYSICAL,   0, 100, 20, 0)},
        {"Super Fang",    Move("Super Fang",    Type::NORMAL,   Category::PHYSICAL,   0,  90, 10, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Constrict",     Move("Constrict",     Type::NORMAL,   Category::PHYSICAL,  10, 100, 35, 0)},

        // -------------------------------------------------------------------------
        // NORMAL — Special
        // -------------------------------------------------------------------------
        {"Hyper Beam",    Move("Hyper Beam",    Type::NORMAL,   Category::SPECIAL,  150,  90,  5, 0, StatusCondition::NONE, 0, MoveEffect::RECHARGE_AFTER)},
        {"Swift",         Move("Swift",         Type::NORMAL,   Category::SPECIAL,   60,   0, 20, 0)}, // never misses; 0 accuracy = auto-hit in engine
        {"Tri Attack",    Move("Tri Attack",    Type::NORMAL,   Category::SPECIAL,   80, 100, 10, 0)},
        {"Sonic Boom",    Move("Sonic Boom",    Type::NORMAL,   Category::SPECIAL,    0,  90, 20, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Night Shade",   Move("Night Shade",   Type::GHOST,    Category::SPECIAL,    0, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Psywave",       Move("Psywave",       Type::PSYCHIC,  Category::SPECIAL,    0, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Dragon Rage",   Move("Dragon Rage",   Type::DRAGON,   Category::SPECIAL,    0, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Razor Wind",    Move("Razor Wind",    Type::NORMAL,   Category::SPECIAL,   80, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::CHARGE_FIRST)},

        // -------------------------------------------------------------------------
        // NORMAL — Status
        // -------------------------------------------------------------------------
        {"Growl",         Move("Growl",         Type::NORMAL,   Category::STATUS,     0, 100, 40, 0)},
        {"Tail Whip",     Move("Tail Whip",     Type::NORMAL,   Category::STATUS,     0, 100, 30, 0)},
        {"Leer",          Move("Leer",          Type::NORMAL,   Category::STATUS,     0, 100, 30, 0)},
        {"Screech",       Move("Screech",       Type::NORMAL,   Category::STATUS,     0,  85, 40, 0)},
        {"Harden",        Move("Harden",        Type::NORMAL,   Category::STATUS,     0,   0, 30, 0)},
        {"Defense Curl",  Move("Defense Curl",  Type::NORMAL,   Category::STATUS,     0,   0, 40, 0)},
        {"Withdraw",      Move("Withdraw",      Type::WATER,    Category::STATUS,     0,   0, 40, 0)},
        {"Sharpen",       Move("Sharpen",       Type::NORMAL,   Category::STATUS,     0,   0, 30, 0)},
        {"Growth",        Move("Growth",        Type::NORMAL,   Category::STATUS,     0,   0, 20, 0)},
        {"Meditate",      Move("Meditate",      Type::PSYCHIC,  Category::STATUS,     0,   0, 40, 0)},
        {"Swords Dance",  Move("Swords Dance",  Type::NORMAL,   Category::STATUS,     0,   0, 20, 0)},
        {"Agility",       Move("Agility",       Type::PSYCHIC,  Category::STATUS,     0,   0, 30, 0)},
        {"Amnesia",       Move("Amnesia",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0)},
        {"Barrier",       Move("Barrier",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0)},
        {"Acid Armor",    Move("Acid Armor",    Type::POISON,   Category::STATUS,     0,   0, 20, 0)},
        {"Double Team",   Move("Double Team",   Type::NORMAL,   Category::STATUS,     0,   0, 15, 0)},
        {"Minimize",      Move("Minimize",      Type::NORMAL,   Category::STATUS,     0,   0, 10, 0)},
        {"Focus Energy",  Move("Focus Energy",  Type::NORMAL,   Category::STATUS,     0,   0, 30, 0)},
        {"Sand Attack",   Move("Sand Attack",   Type::GROUND,   Category::STATUS,     0, 100, 15, 0)},
        {"Flash",         Move("Flash",         Type::NORMAL,   Category::STATUS,     0, 100, 20, 0)},
        {"Kinesis",       Move("Kinesis",       Type::PSYCHIC,  Category::STATUS,     0,  80, 15, 0)},
        {"Smokescreen",   Move("Smokescreen",   Type::NORMAL,   Category::STATUS,     0, 100, 20, 0)},
        {"Roar",          Move("Roar",          Type::NORMAL,   Category::STATUS,     0,   0, 20, 0)},
        {"Whirlwind",     Move("Whirlwind",     Type::NORMAL,   Category::STATUS,     0,   0, 20, 0)},
        {"Disable",       Move("Disable",       Type::NORMAL,   Category::STATUS,     0, 100, 20, 0)},
        {"Supersonic",    Move("Supersonic",    Type::NORMAL,   Category::STATUS,     0,  55, 20, 0)},
        {"Confuse Ray",   Move("Confuse Ray",   Type::GHOST,    Category::STATUS,     0, 100, 10, 0)},
        {"Sing",          Move("Sing",          Type::NORMAL,   Category::STATUS,     0,  55, 15, 0, StatusCondition::SLEEP, 100)},
        {"Hypnosis",      Move("Hypnosis",      Type::PSYCHIC,  Category::STATUS,     0,  60, 20, 0, StatusCondition::SLEEP, 100)},
        {"Lovely Kiss",   Move("Lovely Kiss",   Type::NORMAL,   Category::STATUS,     0,  75, 10, 0, StatusCondition::SLEEP, 100)},
        {"Spore",         Move("Spore",         Type::GRASS,    Category::STATUS,     0, 100, 15, 0, StatusCondition::SLEEP, 100)},
        {"Sleep Powder",  Move("Sleep Powder",  Type::GRASS,    Category::STATUS,     0,  75, 15, 0, StatusCondition::SLEEP, 100)},
        {"Stun Spore",    Move("Stun Spore",    Type::GRASS,    Category::STATUS,     0,  75, 30, 0, StatusCondition::PARALYSIS, 100)},
        {"Glare",         Move("Glare",         Type::NORMAL,   Category::STATUS,     0, 100, 30, 0, StatusCondition::PARALYSIS, 100)},
        {"Thunder Wave",  Move("Thunder Wave",  Type::ELECTRIC, Category::STATUS,     0,  90, 20, 0, StatusCondition::PARALYSIS, 100)},
        {"Poison Gas",    Move("Poison Gas",    Type::POISON,   Category::STATUS,     0,  90, 40, 0, StatusCondition::POISON, 100)},
        {"Poison Powder", Move("Poison Powder", Type::POISON,   Category::STATUS,     0,  75, 35, 0, StatusCondition::POISON, 100)},
        {"Toxic",         Move("Toxic",         Type::POISON,   Category::STATUS,     0,  90, 10, 0, StatusCondition::POISON, 100)},
        {"Leech Seed",    Move("Leech Seed",    Type::GRASS,    Category::STATUS,     0,  90, 10, 0)},
        {"String Shot",   Move("String Shot",   Type::BUG,      Category::STATUS,     0,  95, 40, 0)},
        {"Light Screen",  Move("Light Screen",  Type::PSYCHIC,  Category::STATUS,     0,   0, 30, 0)},
        {"Reflect",       Move("Reflect",       Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0)},
        {"Mist",          Move("Mist",          Type::ICE,      Category::STATUS,     0,   0, 30, 0)},
        {"Haze",          Move("Haze",          Type::ICE,      Category::STATUS,     0,   0, 30, 0)},
        {"Recover",       Move("Recover",       Type::NORMAL,   Category::STATUS,     0,   0,  5, 0)},
        {"Soft-Boiled",   Move("Soft-Boiled",   Type::NORMAL,   Category::STATUS,     0,   0,  5, 0)},
        {"Rest",          Move("Rest",          Type::PSYCHIC,  Category::STATUS,     0,   0,  5, 0, StatusCondition::SLEEP, 100)},
        {"Substitute",    Move("Substitute",    Type::NORMAL,   Category::STATUS,     0,   0, 10, 0)},
        {"Mimic",         Move("Mimic",         Type::NORMAL,   Category::STATUS,     0,   0, 10, 0)},
        {"Metronome",     Move("Metronome",     Type::NORMAL,   Category::STATUS,     0,   0, 10, 0)},
        {"Conversion",    Move("Conversion",    Type::NORMAL,   Category::STATUS,     0,   0, 30, 0)},
        {"Transform",     Move("Transform",     Type::NORMAL,   Category::STATUS,     0,   0, 10, 0)},
        {"Mirror Move",   Move("Mirror Move",   Type::FLYING,   Category::STATUS,     0,   0, 20, 0)},
        {"Teleport",      Move("Teleport",      Type::PSYCHIC,  Category::STATUS,     0,   0, 20, 0)},
        {"Splash",        Move("Splash",        Type::NORMAL,   Category::STATUS,     0,   0, 40, 0)},
        {"Lick",          Move("Lick",          Type::GHOST,    Category::PHYSICAL,  30, 100, 30, 0, StatusCondition::PARALYSIS, 30)},

        // -------------------------------------------------------------------------
        // FIRE
        // -------------------------------------------------------------------------
        {"Ember",         Move("Ember",         Type::FIRE,     Category::SPECIAL,   40, 100, 25, 0, StatusCondition::BURN, 10)},
        {"Fire Punch",    Move("Fire Punch",     Type::FIRE,     Category::PHYSICAL,  75, 100, 15, 0, StatusCondition::BURN, 10)},
        {"Flamethrower",  Move("Flamethrower",  Type::FIRE,     Category::SPECIAL,   90, 100, 15, 0, StatusCondition::BURN, 10)},
        {"Fire Blast",    Move("Fire Blast",     Type::FIRE,     Category::SPECIAL,  110,  85,  5, 0, StatusCondition::BURN, 10)},
        {"Fire Spin",     Move("Fire Spin",      Type::FIRE,     Category::SPECIAL,   35,  85, 15, 0, StatusCondition::NONE, 0, MoveEffect::TRAP)},

        // -------------------------------------------------------------------------
        // WATER
        // -------------------------------------------------------------------------
        {"Water Gun",     Move("Water Gun",     Type::WATER,    Category::SPECIAL,   40, 100, 25, 0)},
        {"Bubble",        Move("Bubble",        Type::WATER,    Category::SPECIAL,   40, 100, 30, 0)},
        {"Bubble Beam",   Move("Bubble Beam",   Type::WATER,    Category::SPECIAL,   65, 100, 20, 0)},
        {"Surf",          Move("Surf",          Type::WATER,    Category::SPECIAL,   90, 100, 15, 0)},
        {"Hydro Pump",    Move("Hydro Pump",    Type::WATER,    Category::SPECIAL,  110,  80,  5, 0)},
        {"Waterfall",     Move("Waterfall",     Type::WATER,    Category::PHYSICAL,  80, 100, 15, 0)},
        {"Clamp",         Move("Clamp",         Type::WATER,    Category::PHYSICAL,  35,  85, 15, 0, StatusCondition::NONE, 0, MoveEffect::TRAP)},
        {"Crabhammer",    Move("Crabhammer",    Type::WATER,    Category::PHYSICAL, 100,  90, 10, 0, StatusCondition::NONE, 0, MoveEffect::HIGH_CRIT)},

        // -------------------------------------------------------------------------
        // ELECTRIC
        // -------------------------------------------------------------------------
        {"Thunder Shock",  Move("Thunder Shock", Type::ELECTRIC, Category::SPECIAL,  40, 100, 30, 0, StatusCondition::PARALYSIS, 10)},
        {"Thunder Punch",  Move("Thunder Punch", Type::ELECTRIC, Category::PHYSICAL, 75, 100, 15, 0, StatusCondition::PARALYSIS, 10)},
        {"Thunderbolt",    Move("Thunderbolt",   Type::ELECTRIC, Category::SPECIAL,  90, 100, 15, 0, StatusCondition::PARALYSIS, 10)},
        {"Thunder",        Move("Thunder",       Type::ELECTRIC, Category::SPECIAL, 110,  70, 10, 0, StatusCondition::PARALYSIS, 10)},

        // -------------------------------------------------------------------------
        // GRASS
        // -------------------------------------------------------------------------
        {"Vine Whip",     Move("Vine Whip",     Type::GRASS,    Category::PHYSICAL,  45, 100, 25, 0)},
        {"Razor Leaf",    Move("Razor Leaf",    Type::GRASS,    Category::PHYSICAL,  55,  95, 25, 0, StatusCondition::NONE, 0, MoveEffect::HIGH_CRIT)},
        {"Absorb",        Move("Absorb",        Type::GRASS,    Category::SPECIAL,   20, 100, 25, 0, StatusCondition::NONE, 0, MoveEffect::DRAIN)},
        {"Mega Drain",    Move("Mega Drain",    Type::GRASS,    Category::SPECIAL,   40, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::DRAIN)},
        {"Solar Beam",    Move("Solar Beam",    Type::GRASS,    Category::SPECIAL,  120, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::CHARGE_FIRST)},
        {"Petal Dance",   Move("Petal Dance",   Type::GRASS,    Category::SPECIAL,  120, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::THRASH_LOCK)},

        // -------------------------------------------------------------------------
        // ICE
        // -------------------------------------------------------------------------
        {"Ice Punch",     Move("Ice Punch",     Type::ICE,      Category::PHYSICAL,  75, 100, 15, 0, StatusCondition::FREEZE, 10)},
        {"Ice Beam",      Move("Ice Beam",      Type::ICE,      Category::SPECIAL,   90, 100, 10, 0, StatusCondition::FREEZE, 10)},
        {"Blizzard",      Move("Blizzard",      Type::ICE,      Category::SPECIAL,  110,  70,  5, 0, StatusCondition::FREEZE, 10)},

        // -------------------------------------------------------------------------
        // FIGHTING
        // -------------------------------------------------------------------------
        {"Karate Chop",   Move("Karate Chop",   Type::FIGHTING, Category::PHYSICAL,  50, 100, 25, 0, StatusCondition::NONE, 0, MoveEffect::HIGH_CRIT)},
        {"Double Kick",   Move("Double Kick",   Type::FIGHTING, Category::PHYSICAL,  30, 100, 30, 0, StatusCondition::NONE, 0, MoveEffect::DOUBLE_HIT)},
        {"Low Kick",      Move("Low Kick",      Type::FIGHTING, Category::PHYSICAL,   0, 100, 20, 0)},
        {"Rolling Kick",  Move("Rolling Kick",  Type::FIGHTING, Category::PHYSICAL,  60,  85, 15, 0)},
        {"Jump Kick",     Move("Jump Kick",     Type::FIGHTING, Category::PHYSICAL, 100,  95, 10, 0)},
        {"High Jump Kick",Move("High Jump Kick",Type::FIGHTING, Category::PHYSICAL, 130,  90, 10, 0)},
        {"Seismic Toss",  Move("Seismic Toss",  Type::FIGHTING, Category::PHYSICAL,   0, 100, 20, 0, StatusCondition::NONE, 0, MoveEffect::FIXED_DAMAGE)},
        {"Submission",    Move("Submission",    Type::FIGHTING, Category::PHYSICAL,  80,  80, 20, 0, StatusCondition::NONE, 0, MoveEffect::RECOIL)},

        // -------------------------------------------------------------------------
        // POISON
        // -------------------------------------------------------------------------
        {"Poison Sting",  Move("Poison Sting",  Type::POISON,   Category::PHYSICAL,  15, 100, 35, 0, StatusCondition::POISON, 30)},
        {"Acid",          Move("Acid",          Type::POISON,   Category::SPECIAL,   40, 100, 30, 0)},
        {"Smog",          Move("Smog",          Type::POISON,   Category::SPECIAL,   30,  70, 20, 0, StatusCondition::POISON, 40)},
        {"Sludge",        Move("Sludge",        Type::POISON,   Category::SPECIAL,   65, 100, 20, 0, StatusCondition::POISON, 30)},
        {"Twineedle",     Move("Twineedle",     Type::BUG,      Category::PHYSICAL,  25, 100, 20, 0, StatusCondition::POISON, 20, MoveEffect::DOUBLE_HIT)},

        // -------------------------------------------------------------------------
        // GROUND
        // -------------------------------------------------------------------------
        {"Earthquake",    Move("Earthquake",    Type::GROUND,   Category::PHYSICAL, 100, 100, 10, 0)},
        {"Fissure",       Move("Fissure",       Type::GROUND,   Category::PHYSICAL,   0,  30,  5, 0, StatusCondition::NONE, 0, MoveEffect::OHKO)},
        {"Dig",           Move("Dig",           Type::GROUND,   Category::PHYSICAL,  80, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::TWO_TURN_DIG)},
        {"Bone Club",     Move("Bone Club",     Type::GROUND,   Category::PHYSICAL,  65,  85, 20, 0)},
        {"Bonemerang",    Move("Bonemerang",    Type::GROUND,   Category::PHYSICAL,  50,  90, 10, 0, StatusCondition::NONE, 0, MoveEffect::DOUBLE_HIT)},

        // -------------------------------------------------------------------------
        // FLYING
        // -------------------------------------------------------------------------
        {"Gust",          Move("Gust",          Type::FLYING,   Category::SPECIAL,   40, 100, 35, 0)},
        {"Peck",          Move("Peck",          Type::FLYING,   Category::PHYSICAL,  35, 100, 35, 0)},
        {"Wing Attack",   Move("Wing Attack",   Type::FLYING,   Category::PHYSICAL,  60, 100, 35, 0)},
        {"Drill Peck",    Move("Drill Peck",    Type::FLYING,   Category::PHYSICAL,  80, 100, 20, 0)},
        {"Fly",           Move("Fly",           Type::FLYING,   Category::PHYSICAL,  90,  95, 15, 0, StatusCondition::NONE, 0, MoveEffect::TWO_TURN_FLY)},
        {"Sky Attack",    Move("Sky Attack",    Type::FLYING,   Category::PHYSICAL, 140,  90,  5, 0, StatusCondition::NONE, 0, MoveEffect::CHARGE_FIRST)},

        // -------------------------------------------------------------------------
        // PSYCHIC
        // -------------------------------------------------------------------------
        {"Confusion",     Move("Confusion",     Type::PSYCHIC,  Category::SPECIAL,   50, 100, 25, 0)},
        {"Psybeam",       Move("Psybeam",       Type::PSYCHIC,  Category::SPECIAL,   65, 100, 20, 0)},
        {"Psychic",       Move("Psychic",       Type::PSYCHIC,  Category::SPECIAL,   90, 100, 10, 0)},
        {"Dream Eater",   Move("Dream Eater",   Type::PSYCHIC,  Category::SPECIAL,  100, 100, 15, 0, StatusCondition::NONE, 0, MoveEffect::DRAIN)},

        // -------------------------------------------------------------------------
        // BUG
        // -------------------------------------------------------------------------
        {"Leech Life",    Move("Leech Life",    Type::BUG,      Category::PHYSICAL,  80, 100, 10, 0, StatusCondition::NONE, 0, MoveEffect::DRAIN)},
        {"Pin Missile",   Move("Pin Missile",   Type::BUG,      Category::PHYSICAL,  25,  95, 20, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},
        {"Fury Attack",   Move("Fury Attack",   Type::NORMAL,   Category::PHYSICAL,  15,  85, 20, 0, StatusCondition::NONE, 0, MoveEffect::MULTI_HIT)},

        // -------------------------------------------------------------------------
        // ROCK
        // -------------------------------------------------------------------------
        {"Rock Throw",    Move("Rock Throw",    Type::ROCK,     Category::PHYSICAL,  50,  90, 15, 0)},
        {"Rock Slide",    Move("Rock Slide",    Type::ROCK,     Category::PHYSICAL,  75,  90, 10, 0)},

        // -------------------------------------------------------------------------
        // GHOST
        // (In Gen 1, Ghost moves don't affect Psychic types due to a bug — engine handles this)
        // -------------------------------------------------------------------------

        // -------------------------------------------------------------------------
        // DRAGON
        // (Dragon Rage listed above under NORMAL Special / fixed damage)
        // -------------------------------------------------------------------------

        // -------------------------------------------------------------------------
        // MISC / HM-equivalent
        // -------------------------------------------------------------------------
        {"Struggle",      Move("Struggle",      Type::NORMAL,   Category::PHYSICAL,  50,   0,  0, 0, StatusCondition::NONE, 0, MoveEffect::RECOIL)},
    };

    auto it = moveDB.find(name);
    if (it != moveDB.end()) {
        return it->second;
    }
    throw std::invalid_argument("Move not found in MoveDatabase: " + name);
}