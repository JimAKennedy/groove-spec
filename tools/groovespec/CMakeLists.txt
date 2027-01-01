# SPDX-License-Identifier: Apache-2.0
# The `groovespec` command. All but its main() is a library, so that the tests can run it
# without starting a process.
add_library(groovespec_command STATIC command.cpp grid.cpp hits.cpp json_writer.cpp needs.cpp page.cpp place.cpp roll.cpp roll_page.cpp section.cpp
  words.cpp)
target_link_libraries(groovespec_command PUBLIC groovespec_json)
target_include_directories(groovespec_command
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
  # The internal JSON parser, to find the place of a refusal that comes without one.
  PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_options(groovespec_command PRIVATE ${_groovespec_warnings})

if(NOT EMSCRIPTEN)
  add_executable(groovespec_program main.cpp)
  set_target_properties(groovespec_program PROPERTIES OUTPUT_NAME groovespec)
  target_link_libraries(groovespec_program PRIVATE groovespec_command)
  target_compile_options(groovespec_program PRIVATE ${_groovespec_warnings})
endif()
