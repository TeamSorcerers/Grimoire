cmake_minimum_required(VERSION 3.20)
project(Grimoire VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Opções configuráveis pelo jogo consumidor
set(GRIM_ASSET_MODE "DIR" CACHE STRING "Modo de assets: DIR, PAK ou EMBED")
set_property(CACHE GRIM_ASSET_MODE PROPERTY STRINGS "DIR" "PAK" "EMBED")
option(GRIM_ENABLE_DEFAULT_FONT "Embute a fonte padrão via #embed" ON)

include(FetchContent)

# SDL3
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-3.2.8
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(SDL3)

# Box2D (v3 em C puro)
FetchContent_Declare(
    box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG        v3.1.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(box2d)

# Biblioteca da Engine
add_library(grimoire STATIC
    src/log.c
    src/vfs.c
    src/pool.c
    src/arena.c
    src/error.c
    src/serde.c
    src/panic.c
    src/event.c
    src/compat.c
    src/window.c
)

add_library(TeamSorcerers::grimoire ALIAS grimoire)

target_include_directories(grimoire
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

# SDL3 e Box2D ficam PRIVATE para não vazar para quem consome a engine
target_link_libraries(grimoire PRIVATE
    SDL3::SDL3
    box2d
)

# Defines das flags
if(GRIM_ASSET_MODE STREQUAL "DIR")
    target_compile_definitions(grimoire PUBLIC GRIM_ASSETS_DIR)
elseif(GRIM_ASSET_MODE STREQUAL "PAK")
    target_compile_definitions(grimoire PUBLIC GRIM_ASSETS_PAK)
elseif(GRIM_ASSET_MODE STREQUAL "EMBED")
    target_compile_definitions(grimoire PUBLIC GRIM_ASSETS_EMBED)
endif()

if(GRIM_ENABLE_DEFAULT_FONT)
    target_compile_definitions(grimoire PUBLIC GRIM_HAS_DEFAULT_FONT)
endif()

# Avisos rigorosos + Sanitizers em Debug
target_compile_options(grimoire PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT WIN32)
    target_compile_options(grimoire PRIVATE -g -O1 -fsanitize=address,undefined)
    target_link_options(grimoire PUBLIC -fsanitize=address,undefined)
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(grimoire PRIVATE -g -O1)
endif()


# Testes unitários organizados por módulo
enable_testing()

foreach(test_name error result serde log arena pool vfs event)
    add_executable(test_${test_name} tests/test_${test_name}.c)
    target_link_libraries(test_${test_name} PRIVATE TeamSorcerers::grimoire)
    add_test(NAME test_${test_name} COMMAND test_${test_name})
endforeach()

add_executable(sandbox examples/sandbox.c)
target_link_libraries(sandbox PRIVATE TeamSorcerers::grimoire)