cmake_minimum_required(VERSION 3.16)

project(PokeSim VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(POKESIM_BUILD_TESTS "Build GoogleTest unit and invariant test suite" ON)
option(POKESIM_BUILD_BENCHMARKS "Build performance and scaling benchmark binary" ON)
option(POKESIM_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(POKESIM_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(POKESIM_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)

if(POKESIM_ENABLE_SANITIZERS)
    set(POKESIM_ENABLE_ASAN ON)
    set(POKESIM_ENABLE_UBSAN ON)
endif()

find_package(Threads REQUIRED)

add_library(pokesim_core STATIC
    src/Move.cpp
    src/Pokemon.cpp
    src/Database.cpp
    src/DamageCalculator.cpp
    src/BattleEngine.cpp
    src/Agent.cpp
)

target_include_directories(pokesim_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(pokesim_core PUBLIC cxx_std_17)

function(pokesim_apply_flags target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        set(san_list "")
        if(POKESIM_ENABLE_ASAN)
            list(APPEND san_list "address")
        endif()
        if(POKESIM_ENABLE_UBSAN)
            list(APPEND san_list "undefined")
        endif()
        if(san_list)
            string(JOIN "," san_flags ${san_list})
            target_compile_options(${target_name} PRIVATE
                -fsanitize=${san_flags}
                -fno-omit-frame-pointer
                -fno-sanitize-recover=all
            )
            target_link_options(${target_name} PRIVATE
                -fsanitize=${san_flags}
            )
        endif()
    endif()
endfunction()

pokesim_apply_flags(pokesim_core)

add_executable(PokeSim src/main.cpp)
target_link_libraries(PokeSim PRIVATE pokesim_core)
pokesim_apply_flags(PokeSim)

if(POKESIM_BUILD_BENCHMARKS)
    add_executable(PokeSimBench bench/benchmark.cpp)
    target_link_libraries(PokeSimBench PRIVATE pokesim_core Threads::Threads)
    pokesim_apply_flags(PokeSimBench)
endif()

if(POKESIM_BUILD_TESTS)
    enable_testing()
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(pokesim_tests
        tests/test_database_and_types.cpp
        tests/test_damage_and_stats.cpp
        tests/test_mechanics_and_state_machine.cpp
        tests/test_determinism_and_invariants.cpp
    )
    target_link_libraries(pokesim_tests PRIVATE pokesim_core GTest::gtest_main Threads::Threads)
    pokesim_apply_flags(pokesim_tests)

    include(GoogleTest)
    gtest_discover_tests(pokesim_tests DISCOVERY_TIMEOUT 30)
endif()
