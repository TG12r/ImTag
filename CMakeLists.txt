cmake_minimum_required(VERSION 3.20)

project(ImTag VERSION 0.1.0 LANGUAGES C CXX)

# ==============================================================================
# CONFIGURACIÓN GENERAL
# ==============================================================================
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# LIBRERÍA NÚCLEO (ImTagCore)
# ==============================================================================
add_library(ImTagCore STATIC
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/generator/generator.cpp
    src/style/style_parser.cpp
    src/style/style_resolver.cpp
)

target_include_directories(ImTagCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(ImTagCore PRIVATE /W4)
else()
    target_compile_options(ImTagCore PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ==============================================================================
# EJECUTABLE CLI (ImTag)
# ==============================================================================
add_executable(ImTag
    src/main.cpp
)

target_link_libraries(ImTag PRIVATE
    ImTagCore
)

if(MSVC)
    target_compile_options(ImTag PRIVATE /W4)
else()
    target_compile_options(ImTag PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ==============================================================================
# TESTS UNITARIOS (CTest)
# ==============================================================================
enable_testing()

add_executable(ImTagTests
    tests/unit_tests.cpp
)

target_link_libraries(ImTagTests PRIVATE
    ImTagCore
)

if(MSVC)
    target_compile_options(ImTagTests PRIVATE /W4)
else()
    target_compile_options(ImTagTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME ImTagUnitTests COMMAND ImTagTests)


