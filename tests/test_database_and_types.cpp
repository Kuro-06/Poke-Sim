#include "Database.hpp"
#include "Pokemon.hpp"
#include "TypeChart.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>

using namespace pokesim;

TEST(DatabaseAndTypes, CompileTimeSizesAndTrivialCopyability) {
    EXPECT_EQ(kSpeciesTable.size(), 151U);
    EXPECT_EQ(kMoveTable.size(), 163U);
    EXPECT_TRUE(std::is_trivially_copyable_v<SpeciesSpec>);
    EXPECT_TRUE(std::is_trivially_copyable_v<MoveSpec>);
    EXPECT_TRUE(std::is_trivially_copyable_v<Move>);
    EXPECT_TRUE(std::is_trivially_copyable_v<Pokemon>);
    EXPECT_LE(sizeof(Move), 4U);
    EXPECT_LE(sizeof(Pokemon), 96U);
    EXPECT_EQ(sizeof(TypeChart::kTable), 256U);
}

TEST(DatabaseAndTypes, EverySpeciesAndMoveRoundTripsViaStringViewBinarySearch) {
    for (std::size_t i = 0; i < kSpeciesTable.size(); ++i) {
        const auto& spec = kSpeciesTable[i];
        EXPECT_EQ(static_cast<std::size_t>(spec.id), i);
        EXPECT_NE(spec.type1, Type::NONE);
        EXPECT_NE(spec.type1, spec.type2) << "Mono-type species must use Type::NONE: " << spec.name;

        const auto found = findSpeciesByName(spec.name);
        ASSERT_TRUE(found.has_value()) << "Missing from sorted index: " << spec.name;
        EXPECT_EQ(*found, spec.id);
    }

    for (std::size_t i = 0; i < kMoveTable.size(); ++i) {
        const auto& spec = kMoveTable[i];
        EXPECT_EQ(static_cast<std::size_t>(spec.id), i);

        const auto found = findMoveByName(spec.name);
        ASSERT_TRUE(found.has_value()) << "Missing from sorted index: " << spec.name;
        EXPECT_EQ(*found, spec.id);
    }
}

TEST(DatabaseAndTypes, InvalidLookupsFailCleanly) {
    EXPECT_FALSE(findSpeciesByName("MissingNo").has_value());
    EXPECT_FALSE(findMoveByName("NotAMove").has_value());
    EXPECT_THROW(Pokedex::getSpecies("MissingNo"), std::invalid_argument);
    EXPECT_THROW(MoveDatabase::getMove("NotAMove"), std::invalid_argument);
}

TEST(DatabaseAndTypes, Gen1TypeChartAndNoMonoTypeSquaring) {
    // Gen 1 quirks
    EXPECT_FLOAT_EQ(TypeChart::getEffectiveness(Type::GHOST, Type::PSYCHIC), 0.0f);
    EXPECT_FLOAT_EQ(TypeChart::getEffectiveness(Type::BUG, Type::POISON), 2.0f);
    EXPECT_FLOAT_EQ(TypeChart::getEffectiveness(Type::POISON, Type::BUG), 2.0f);
    EXPECT_FLOAT_EQ(TypeChart::getEffectiveness(Type::NORMAL, Type::GHOST), 0.0f);
    EXPECT_FLOAT_EQ(TypeChart::getEffectiveness(Type::ELECTRIC, Type::GROUND), 0.0f);

    // Regression test: mono-type Charmander (FIRE, NONE) must take 2x from Water, NOT 4x
    const Pokemon charmander = Pokedex::getSpecies(SpeciesId::Charmander);
    EXPECT_EQ(charmander.type1(), Type::FIRE);
    EXPECT_EQ(charmander.type2(), Type::NONE);
    EXPECT_FLOAT_EQ(TypeChart::getDualEffectiveness(Type::WATER, charmander.type1(), charmander.type2()), 2.0f);
    EXPECT_FLOAT_EQ(TypeChart::getDualEffectiveness(Type::FIRE, charmander.type1(), charmander.type2()), 0.5f);

    // Even if defensively called with duplicate types, dual multiplier must not square
    EXPECT_FLOAT_EQ(TypeChart::getDualEffectiveness(Type::WATER, Type::FIRE, Type::FIRE), 2.0f);

    // Dual-type 4x weakness (Water vs Golem ROCK/GROUND) and 0.25x resistance
    const Pokemon golem = Pokedex::getSpecies(SpeciesId::Golem);
    EXPECT_FLOAT_EQ(TypeChart::getDualEffectiveness(Type::WATER, golem.type1(), golem.type2()), 4.0f);
    EXPECT_FLOAT_EQ(TypeChart::getDualEffectiveness(Type::ELECTRIC, golem.type1(), golem.type2()), 0.0f);
}
