# SPDX-License-Identifier: Apache-2.0
# An engine that plays a groove spec into a MIDI file. It is a project of its own, and uses
# groovespec as yours would.
cmake_minimum_required(VERSION 3.16)
project(midi_engine LANGUAGES CXX)

# This engine lives in groovespec's repository. Yours would fetch it, with FetchContent or as
# a submodule, and then link the same target.
set(GROOVESPEC_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/../.. CACHE PATH "The groovespec library")
add_subdirectory(${GROOVESPEC_SOURCE} groovespec)

if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Werror)
endif()

add_library(engine STATIC engine.cpp)
target_link_libraries(engine PUBLIC groovespec::groovespec_json)
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(midi-engine main.cpp midi_file.cpp)
target_link_libraries(midi-engine PRIVATE engine)

enable_testing()
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_executable(ahead_and_live test/ahead_and_live.cpp)
target_link_libraries(ahead_and_live PRIVATE engine)
add_test(NAME MidiEngine.PlaysEveryCase
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/test/check_midi.py
    $<TARGET_FILE:midi-engine> $<TARGET_FILE:ahead_and_live>)
