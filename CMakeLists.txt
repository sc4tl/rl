cmake_minimum_required(VERSION 3.24)
project(rl_course LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(RL_BUILD_TESTS "Build unit tests (fetches Catch2)" ON)
option(RL_BUILD_PYTHON "Build pybind11 bindings (needs pybind11 in the Python env)" ON)

# --- Our code: header-only for now, one folder per module under src/ ---------
add_library(rl_core INTERFACE)
target_include_directories(rl_core INTERFACE src)
target_compile_features(rl_core INTERFACE cxx_std_20)

add_library(rl_warnings INTERFACE)
target_compile_options(rl_warnings INTERFACE -Wall -Wextra -Wpedantic -Wshadow)

# --- Tetris: the game logic from cpp-tetris, compiled unmodified, without Qt --
set(TETRIS_DIR ${CMAKE_SOURCE_DIR}/cpp-tetris/Tetris)
add_library(tetris_core STATIC
  ${TETRIS_DIR}/Piece.cpp
  ${TETRIS_DIR}/PieceFactory.cpp
  ${TETRIS_DIR}/Pile.cpp
  ${TETRIS_DIR}/Boardgame.cpp)
target_include_directories(tetris_core SYSTEM PUBLIC ${TETRIS_DIR})
target_compile_options(tetris_core PRIVATE -w)  # third-party code, we don't touch it

# --- Apps ---------------------------------------------------------------------
add_executable(bandit_demo apps/bandit_demo.cpp)
target_link_libraries(bandit_demo PRIVATE rl_core rl_warnings)

# --- Tests --------------------------------------------------------------------
if(RL_BUILD_TESTS)
  include(FetchContent)
  FetchContent_Declare(Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(Catch2)

  add_executable(rl_tests tests/test_core.cpp tests/test_bandits.cpp tests/test_tetris_core.cpp)
  target_link_libraries(rl_tests PRIVATE rl_core rl_warnings tetris_core Catch2::Catch2WithMain)

  enable_testing()
  include(${catch2_SOURCE_DIR}/extras/Catch.cmake)
  catch_discover_tests(rl_tests)
endif()

# --- Python bindings (optional: the C++ core builds without Python) -----------
if(RL_BUILD_PYTHON)
  find_package(Python 3.10 COMPONENTS Interpreter Development.Module)
  if(Python_FOUND)
    execute_process(COMMAND ${Python_EXECUTABLE} -m pybind11 --cmakedir
      OUTPUT_VARIABLE pybind11_DIR OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  endif()
  find_package(pybind11 CONFIG QUIET)
  if(pybind11_FOUND)
    pybind11_add_module(rlcpp python/bindings.cpp)
    target_link_libraries(rlcpp PRIVATE rl_core rl_warnings)
    set_target_properties(rlcpp PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/python)
  else()
    message(WARNING "pybind11 not found, skipping Python bindings. "
                    "Configure with -DPython_EXECUTABLE=<venv>/bin/python.")
  endif()
endif()
