cmake_minimum_required(VERSION 3.10)

project(PokeSim)

include_directories(include)

add_executable(PokeSim 
    src/main.cpp 
    src/Move.cpp
    src/Pokemon.cpp
    src/TypeChart.cpp
    src/DamageCalculator.cpp
    src/BattleEngine.cpp
    src/Database.cpp
)