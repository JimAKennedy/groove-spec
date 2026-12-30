# SPDX-License-Identifier: Apache-2.0
# An engine that plays a groove spec into a MIDI file. It is a project of its own, and uses
# groovespec as yours would.
cmake_minimum_required(VERSION 3.16)
project(midi_engine LANGUAGES CXX)

# This engine lives in groovespec's own repository, so it builds the library beside it and
# downloads nothing. Without this line, what follows fetches the release it names.
set(FETCHCONTENT_SOURCE_DIR_GROOVESPEC ${CMAKE_CURRENT_SOURCE_DIR}/../.. CACHE PATH "")

# region:fetch
include(FetchContent)
FetchContent_Declare(groovespec
  GIT_REPOSITORY https://github.com/JimAKennedy/groove-spec.git
  GIT_TAG v7.0.0)
FetchContent_MakeAvailable(groovespec)
# endregion:fetch

if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Werror)
endif()

add_library(engine STATIC engine.cpp)
# region:link
target_link_libraries(engine PUBLIC groovespec::groovespec_json)
# endregion:link
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(midi-engine main.cpp midi_file.cpp)
target_link_libraries(midi-engine PRIVATE engine)

add_executable(drums drums.cpp)
target_link_libraries(drums PRIVATE groovespec::groovespec_json)

enable_testing()
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
add_executable(ahead_and_live test/ahead_and_live.cpp)
target_link_libraries(ahead_and_live PRIVATE engine)
add_test(NAME MidiEngine.PlaysEveryCase
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/test/check_midi.py
    $<TARGET_FILE:midi-engine> $<TARGET_FILE:ahead_and_live> $<TARGET_FILE:drums>)
add_test(NAME MidiEngine.MadeTheFiles
  COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/test/check_files.py $<TARGET_FILE:midi-engine>)
add_executable(drums_live test/drums_live.cpp)
target_link_libraries(drums_live PRIVATE groovespec::groovespec_json)
set(PIECES ${CMAKE_CURRENT_SOURCE_DIR}/../pieces)
add_test(NAME Drums.AllocatesNothingLive
  COMMAND drums_live ${PIECES}/phasing.json ${PIECES}/club.json ${PIECES}/polymetric.json)
