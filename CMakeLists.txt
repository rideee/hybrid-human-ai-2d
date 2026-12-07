cmake_minimum_required(VERSION 3.20)

project(
    HybridHumanAI2D
    VERSION 0.1.0
    DESCRIPTION "Modular C11 2D game engine with LLM-first tooling"
    LANGUAGES C
)

option(ENGINE_BUILD_HEADLESS "Build the headless validation executable" ON)
option(ENGINE_BUILD_TESTS "Enable automated tests" ON)

add_library(engine_core STATIC
    src/core/core.c
)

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
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
    endif()
endfunction()

engine_enable_warnings(engine_core)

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

    add_test(NAME headless_self_test COMMAND engine_headless --self-test)
    add_test(NAME headless_version COMMAND engine_headless --version)
    set_tests_properties(headless_version PROPERTIES
        PASS_REGULAR_EXPRESSION "engine_headless ${PROJECT_VERSION}"
    )
endif()
