cmake_minimum_required(VERSION 3.20)
project(NightmareOnElmStreetRecomp C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
# One source for the release version. FORCE replaces a stale cached value in
# older build trees, so a version bump always reaches the next build.
set(NESRECOMP_GAME_VERSION "1.0.2" CACHE STRING "Game release version" FORCE)

set(NESRECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/nesrecomp" CACHE PATH "NESRecomp engine checkout")
set(NESRECOMP_ROM "" CACHE FILEPATH "A Nightmare on Elm Street (USA) NES ROM (not distributed)")
set(NESRECOMP_CYCLE_SEEDS "${CMAKE_CURRENT_SOURCE_DIR}/cyc_seeds.txt" CACHE FILEPATH "Cycle coverage seeds")
set(NESRECOMP_HOST_COMPILER "" CACHE FILEPATH "Optional prebuilt host NESRecomp compiler")
# Link the pinned static zlib copy instead of a system zlib1.dll, so the packaged
# exe has no extra runtime DLL that the NESRecomp Windows packager does not copy.
set(RECOMP_PERSISTENCE_ZLIB "BUNDLED" CACHE STRING "zlib provider: AUTO, SYSTEM or BUNDLED")
if(RECOMP_PERSISTENCE_ZLIB STREQUAL "AUTO")
    # Migrate older build trees whose cached engine default was AUTO.
    set(RECOMP_PERSISTENCE_ZLIB "BUNDLED" CACHE STRING "zlib provider: AUTO, SYSTEM or BUNDLED" FORCE)
endif()

find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)

if(NOT EXISTS "${NESRECOMP_ROM}")
    message(FATAL_ERROR "Set NESRECOMP_ROM to your own copy of A Nightmare on Elm Street (USA).nes")
endif()
execute_process(COMMAND "${Python3_EXECUTABLE}" -c
    "import sys,zlib;d=open(sys.argv[1],'rb').read();print('%08X'%(zlib.crc32(d[16:] if d[:4]==b'NES\\x1a' else d)&0xffffffff))"
    "${NESRECOMP_ROM}" OUTPUT_VARIABLE NM_ROM_CRC OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE NM_CRC_RC)
if(NOT NM_CRC_RC EQUAL 0)
    message(FATAL_ERROR "Cannot read ROM: ${NESRECOMP_ROM}")
endif()
if(NOT NM_ROM_CRC STREQUAL "DA2CB59A")
    message(FATAL_ERROR "Unsupported ROM (payload CRC32 ${NM_ROM_CRC}). This recomp needs A Nightmare on Elm Street (USA), payload CRC32 DA2CB59A.")
endif()

include("${NESRECOMP_ROOT}/runner/cyc/project.cmake")

set(NM_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src")
nesrecomp_add_cycle_game(NightmareOnElmStreetRecomp
    ROM "${NESRECOMP_ROM}"
    GAME_CONFIG "${CMAKE_CURRENT_SOURCE_DIR}/game.toml"
    RECOMPILER "${NESRECOMP_HOST_COMPILER}"
    SEED_FILE "${NESRECOMP_CYCLE_SEEDS}"
    GAME_ID "nightmare-on-elm-street"
    PLAYERS 4
    BOXART "${CMAKE_CURRENT_SOURCE_DIR}/boxart.tga"
    HOST_EXTRAS
        "${NM_SRC}/nightmare_extras.c"
        "${NM_SRC}/nightmare_achievements.c")

target_include_directories(NightmareOnElmStreetRecomp PRIVATE "${NM_SRC}")
target_compile_definitions(NightmareOnElmStreetRecomp PRIVATE "NM_VERSION=\"${NESRECOMP_GAME_VERSION}\"")

# Recomp Achievements SDK (events lists; no console memory reader needed).
set(RL_ACH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/RecompAchievements/sdk")
file(GLOB RL_ACH_RC_SRC
    "${RL_ACH}/third_party/rcheevos/src/runtime/*.c"
    "${RL_ACH}/third_party/rcheevos/src/util/*.c")
target_sources(NightmareOnElmStreetRecomp PRIVATE
    "${RL_ACH}/src/rl_achievements.c"
    "${RL_ACH}/src/rl_ra.c"
    "${RL_ACH}/src/rl_ra_http.c"
    "${RL_ACH}/third_party/cjson/cJSON.c"
    ${RL_ACH_RC_SRC})
target_include_directories(NightmareOnElmStreetRecomp PRIVATE
    "${RL_ACH}/include"
    "${RL_ACH}/third_party/rcheevos/include"
    "${RL_ACH}/third_party/rcheevos/src"
    "${RL_ACH}/third_party/cjson")
target_compile_definitions(NightmareOnElmStreetRecomp PRIVATE RC_DISABLE_LUA)
