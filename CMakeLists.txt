cmake_minimum_required(VERSION 3.16)

project(RiftRogue VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(PROJECT_NAME RiftRogue)

find_package(SDL2 CONFIG REQUIRED)

# ---- Shared library sources (used by both the game and the tests) ----------
# Everything except main.cpp. By putting the sources in a separate variable
# and compiling into a static library, both the game binary and the test
# binary can link the same code without duplicating build rules.
set(RIFTROGUE_LIB_SOURCES
    src/core/Game.cpp
    src/entities/Entity.cpp
    src/entities/Unit.cpp
    src/entities/Champion.cpp
    src/entities/Minion.cpp
    src/entities/Tower.cpp
    src/entities/BaseCore.cpp
    src/entities/Projectile.cpp
    src/utils/Vector2.cpp
    src/systems/Lane.cpp
    src/systems/Map.cpp
    src/systems/WaveManager.cpp
    src/systems/CollisionSystem.cpp
    src/systems/TargetingSystem.cpp
    src/systems/CombatSystem.cpp
    src/systems/ChampionAIController.cpp
    src/systems/BitmapFont.cpp
    src/systems/HUD.cpp
    src/systems/Shop.cpp
    src/data/Items.cpp
)

# Static library so the main game and the test binary can both link
# to the same object code without rebuilding.
add_library(riftrogue_lib STATIC ${RIFTROGUE_LIB_SOURCES})
target_include_directories(riftrogue_lib PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(riftrogue_lib PUBLIC SDL2::SDL2)

if(MSVC)
    target_compile_options(riftrogue_lib PRIVATE /W4 /permissive-)
else()
    target_compile_options(riftrogue_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- Game executable -------------------------------------------------------
add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE riftrogue_lib SDL2::SDL2main)

# ---- Tests -----------------------------------------------------------------
# Small hand-rolled test harness — zero external test framework
# dependencies. See tests/TestHarness.h for the rationale.
#
# Disable tests with:  cmake -DRIFTROGUE_BUILD_TESTS=OFF ..
option(RIFTROGUE_BUILD_TESTS "Build RiftRogue unit tests" ON)

if(RIFTROGUE_BUILD_TESTS)
    enable_testing()

    set(RIFTROGUE_TEST_SOURCES
        tests/main.cpp
        tests/Vector2_test.cpp
        tests/UnitDamage_test.cpp
        tests/Targeting_test.cpp
        tests/WaveManager_test.cpp
        tests/Items_test.cpp
        tests/Abilities_test.cpp
        tests/BaseCore_test.cpp
    )

    add_executable(riftrogue_tests ${RIFTROGUE_TEST_SOURCES})
    target_include_directories(riftrogue_tests PRIVATE ${PROJECT_SOURCE_DIR}/tests)
    target_link_libraries(riftrogue_tests PRIVATE riftrogue_lib)

    if(MSVC)
        target_compile_options(riftrogue_tests PRIVATE /W4 /permissive-)
    else()
        target_compile_options(riftrogue_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    # Register with CTest so `ctest` / `cmake --build --target test` works.
    add_test(NAME RiftRogueUnitTests COMMAND riftrogue_tests)
endif()
