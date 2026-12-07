cmake_minimum_required(VERSION 3.16)
project(ChessCore VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CHESS_CORE_SOURCES
    src/Position.cpp
    src/Move.cpp
    src/Board.cpp
    src/MoveGenerator.cpp
    src/GameState.cpp
)

add_library(chess_core_lib STATIC ${CHESS_CORE_SOURCES})
target_include_directories(chess_core_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(chess_core_lib PRIVATE /W4)
else()
    target_compile_options(chess_core_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(EMSCRIPTEN)
    add_executable(chess_core src/bindings.cpp)
    target_link_libraries(chess_core PRIVATE chess_core_lib)

    set_target_properties(chess_core PROPERTIES
        OUTPUT_NAME "chess_core"
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../frontend/public/wasm"
    )

    target_link_options(chess_core PRIVATE
        "--bind"
        "-sWASM=1"
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=createChessModule"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sENVIRONMENT=web"
        "-O2"
    )
else()
    # Native unit test executable
    enable_testing()
    add_executable(chess_tests
        ../tests/MoveGenerationTests.cpp
        ../tests/SpecialMovesTests.cpp
        ../tests/GameStateTests.cpp
    )
    target_link_libraries(chess_tests PRIVATE chess_core_lib)
    target_include_directories(chess_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../tests)
    add_test(NAME ChessCoreTests COMMAND chess_tests)
endif()
