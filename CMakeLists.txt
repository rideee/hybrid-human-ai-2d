cmake_minimum_required(VERSION 3.20)

project(
    HybridHumanAI2D
    VERSION 0.12.0
    DESCRIPTION "Modular C11 2D game engine with LLM-first tooling"
    LANGUAGES C
)

option(ENGINE_BUILD_HEADLESS "Build the headless validation executable" ON)
option(ENGINE_BUILD_TESTS "Enable automated tests" ON)
option(ENGINE_DEVELOPER "Enable development hot-reload" ON)
option(ENGINE_WITH_RAYLIB "Build the optional Raylib 5.5 platform adapter" OFF)
option(ENGINE_BUILD_EDITOR "Build the Nuklear editor when Raylib and DEVELOPER are enabled" ON)
option(ENGINE_BUILD_GAME "Build the editor-free game target" ON)

add_library(cjson STATIC
    third_party/cjson/cJSON.c
)
target_include_directories(cjson PUBLIC third_party/cjson)
set_target_properties(cjson PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
)

add_library(engine_core STATIC
    src/core/arena.c
    src/core/core.c
    src/core/json.c
    src/core/events.c
    src/diagnostics/diagnostics.c
    src/ecs/ecs.c
    src/input/input.c
    src/animation/animation.c
    src/tilemap/tilemap.c
    src/physics/physics.c
    src/navigation/navigation.c
    src/assets/assets.c
    src/assets/asset_pack.c
    src/save/save.c
    src/render/render.c
    src/render/camera.c
    src/audio/audio.c
)
if(ENGINE_DEVELOPER)
    target_compile_definitions(engine_core PUBLIC DEVELOPER=1)
else()
    target_compile_definitions(engine_core PUBLIC DEVELOPER=0)
endif()
target_link_libraries(engine_core PUBLIC cjson)
if(UNIX)
    target_link_libraries(engine_core PUBLIC m)
endif()

add_library(HybridHumanAI2D::engine_core ALIAS engine_core)

target_include_directories(engine_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(engine_core PUBLIC c_std_11)
set_target_properties(engine_core PROPERTIES
    C_EXTENSIONS OFF
    C_STANDARD_REQUIRED ON
)

function(engine_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
    endif()
endfunction()

engine_enable_warnings(engine_core)

add_library(engine_editor_core STATIC
    src/editor/editor.c
    src/editor/editor_map.c
    src/editor/editor_inspector.c
    src/editor/editor_tool.c
    src/editor/tools/tool_trigger_switch.c
)
target_link_libraries(engine_editor_core PUBLIC HybridHumanAI2D::engine_core)
target_compile_features(engine_editor_core PUBLIC c_std_11)
set_target_properties(engine_editor_core PROPERTIES
    C_EXTENSIONS OFF
    C_STANDARD_REQUIRED ON
)
engine_enable_warnings(engine_editor_core)
add_library(HybridHumanAI2D::engine_editor_core ALIAS engine_editor_core)

add_library(platformer_game STATIC
    game/platformer/platformer.c
)
target_include_directories(platformer_game PUBLIC game/platformer)
target_link_libraries(platformer_game PUBLIC HybridHumanAI2D::engine_core)
target_compile_features(platformer_game PUBLIC c_std_11)
set_target_properties(platformer_game PROPERTIES
    C_EXTENSIONS OFF
    C_STANDARD_REQUIRED ON
)
engine_enable_warnings(platformer_game)

if(ENGINE_BUILD_GAME)
    add_executable(engine_pack tools_cli/engine_pack.c)
    target_link_libraries(engine_pack PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_pack)

    add_executable(engine_game tools_cli/engine_game.c game/demo.c)
    target_include_directories(engine_game PRIVATE game)
    target_link_libraries(engine_game PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_game)
endif()

if(ENGINE_WITH_RAYLIB)
    set(BUILD_EXAMPLES OFF CACHE BOOL "Build Raylib examples" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "Build Raylib games" FORCE)
    add_subdirectory(third_party/raylib)
    add_library(engine_raylib STATIC
        src/platform/raylib_platform.c
    )
    target_link_libraries(engine_raylib PUBLIC HybridHumanAI2D::engine_core raylib)
    target_compile_features(engine_raylib PUBLIC c_std_11)
    set_target_properties(engine_raylib PROPERTIES
        C_EXTENSIONS OFF
        C_STANDARD_REQUIRED ON
    )
    engine_enable_warnings(engine_raylib)
    add_library(HybridHumanAI2D::engine_raylib ALIAS engine_raylib)

    add_executable(engine_platformer tools_cli/engine_platformer.c)
    target_link_libraries(engine_platformer PRIVATE platformer_game HybridHumanAI2D::engine_raylib)
    engine_enable_warnings(engine_platformer)

    if(ENGINE_BUILD_EDITOR AND ENGINE_DEVELOPER)
        add_library(engine_editor_support STATIC
            src/editor/nuklear_raylib.c
        )
        target_include_directories(engine_editor_support SYSTEM PRIVATE third_party/nuklear)
        target_link_libraries(engine_editor_support PUBLIC HybridHumanAI2D::engine_raylib)

        add_executable(engine_editor tools_cli/engine_editor.c)
        target_include_directories(engine_editor SYSTEM PRIVATE third_party/nuklear)
        target_link_libraries(engine_editor PRIVATE
            HybridHumanAI2D::engine_editor_core
            engine_editor_support
        )
        target_compile_definitions(engine_editor PRIVATE DEVELOPER=1)
        engine_enable_warnings(engine_editor)
    endif()
endif()

if(ENGINE_BUILD_HEADLESS)
    add_executable(engine_headless
        tools_cli/engine_headless.c
    )
    target_link_libraries(engine_headless PRIVATE HybridHumanAI2D::engine_core)
    target_compile_definitions(engine_headless PRIVATE ENGINE_HEADLESS_BUILD=1)
    engine_enable_warnings(engine_headless)
endif()

if(ENGINE_BUILD_TESTS)
    if(NOT ENGINE_BUILD_HEADLESS)
        message(FATAL_ERROR "ENGINE_BUILD_TESTS requires ENGINE_BUILD_HEADLESS=ON")
    endif()

    enable_testing()

    add_executable(engine_memory_headless
        tools_cli/test_memory_headless.c
    )
    target_link_libraries(engine_memory_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_memory_headless)

    add_executable(engine_diagnostics_headless
        tools_cli/test_diagnostics_headless.c
    )
    target_link_libraries(engine_diagnostics_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_diagnostics_headless)

    add_executable(engine_ecs_json_headless
        tools_cli/test_ecs_json_headless.c
    )
    target_link_libraries(engine_ecs_json_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_ecs_json_headless)

    add_executable(engine_gameplay_headless
        tools_cli/test_gameplay_headless.c
    )
    target_link_libraries(engine_gameplay_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_gameplay_headless)

    add_executable(engine_tilemap_physics_headless
        tools_cli/test_tilemap_physics_headless.c
    )
    target_link_libraries(engine_tilemap_physics_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_tilemap_physics_headless)

    add_executable(engine_assets_save_headless
        tools_cli/test_assets_save_headless.c
    )
    target_link_libraries(engine_assets_save_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_assets_save_headless)

    add_executable(engine_render_audio_headless
        tools_cli/test_render_audio_headless.c
    )
    target_link_libraries(engine_render_audio_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_render_audio_headless)

    add_executable(engine_asset_pack_headless
        tools_cli/test_asset_pack_headless.c
    )
    target_link_libraries(engine_asset_pack_headless PRIVATE HybridHumanAI2D::engine_core)
    engine_enable_warnings(engine_asset_pack_headless)

    add_executable(engine_editor_headless
        tools_cli/test_editor_headless.c
    )
    target_link_libraries(engine_editor_headless PRIVATE HybridHumanAI2D::engine_editor_core)
    engine_enable_warnings(engine_editor_headless)

    add_executable(engine_editor_map_headless
        tools_cli/test_editor_map_headless.c
    )
    target_link_libraries(engine_editor_map_headless PRIVATE HybridHumanAI2D::engine_editor_core)
    engine_enable_warnings(engine_editor_map_headless)

    add_executable(engine_editor_tool_headless
        tools_cli/test_editor_tool_headless.c
    )
    target_link_libraries(engine_editor_tool_headless PRIVATE HybridHumanAI2D::engine_editor_core)
    engine_enable_warnings(engine_editor_tool_headless)

    add_executable(engine_platformer_headless tools_cli/test_platformer_headless.c)
    target_link_libraries(engine_platformer_headless PRIVATE platformer_game)
    engine_enable_warnings(engine_platformer_headless)

    add_executable(engine_platformer_pack_validate tools_cli/platformer_pack_validate.c)
    target_link_libraries(engine_platformer_pack_validate PRIVATE platformer_game)
    engine_enable_warnings(engine_platformer_pack_validate)

    add_test(NAME platformer_headless COMMAND engine_platformer_headless)
    set_tests_properties(platformer_headless PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME asset_pack_headless COMMAND engine_asset_pack_headless)
    add_test(NAME headless_self_test COMMAND engine_headless --self-test)
    add_test(NAME memory_headless COMMAND engine_memory_headless)
    add_test(NAME diagnostics_headless COMMAND engine_diagnostics_headless)
    add_test(NAME ecs_json_headless COMMAND engine_ecs_json_headless)
    add_test(NAME gameplay_headless COMMAND engine_gameplay_headless)
    add_test(NAME tilemap_physics_headless COMMAND engine_tilemap_physics_headless)
    add_test(NAME assets_save_headless COMMAND engine_assets_save_headless)
    add_test(NAME render_audio_headless COMMAND engine_render_audio_headless)
    add_test(NAME editor_headless COMMAND engine_editor_headless)
    add_test(NAME editor_map_headless COMMAND engine_editor_map_headless)
    add_test(NAME editor_tool_headless COMMAND engine_editor_tool_headless)
    if(ENGINE_BUILD_GAME)
        add_test(NAME production_pack
            COMMAND engine_pack ${CMAKE_CURRENT_SOURCE_DIR}/assets/demo.manifest ${CMAKE_CURRENT_BINARY_DIR}/demo.hha)
        set_tests_properties(production_pack PROPERTIES
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            FIXTURES_SETUP production_archive)
        add_test(NAME production_vertical_slice
            COMMAND engine_game --pack ${CMAKE_CURRENT_BINARY_DIR}/demo.hha)
        set_tests_properties(production_vertical_slice PROPERTIES
            FIXTURES_REQUIRED production_archive
            PASS_REGULAR_EXPRESSION "\"completed\": true")
        add_test(NAME platformer_pack
            COMMAND engine_pack ${CMAKE_CURRENT_SOURCE_DIR}/assets/platformer.manifest ${CMAKE_CURRENT_BINARY_DIR}/platformer.hha)
        set_tests_properties(platformer_pack PROPERTIES
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            FIXTURES_SETUP platformer_archive)
        add_test(NAME platformer_pack_validate
            COMMAND engine_platformer_pack_validate ${CMAKE_CURRENT_BINARY_DIR}/platformer.hha)
        set_tests_properties(platformer_pack_validate PROPERTIES
            FIXTURES_REQUIRED platformer_archive)
    endif()
    add_test(NAME headless_version COMMAND engine_headless --version)
    set_tests_properties(headless_version PROPERTIES
        PASS_REGULAR_EXPRESSION "engine_headless ${PROJECT_VERSION}"
    )
endif()
