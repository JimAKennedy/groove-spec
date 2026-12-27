# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.16)
project(groovespec LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
  set(_groovespec_top_level ON)
else()
  set(_groovespec_top_level OFF)
endif()

option(GROOVESPEC_BUILD_TESTS "Build the groovespec tests" ${_groovespec_top_level})
option(GROOVESPEC_BUILD_TOOLS "Build the groovespec command" ${_groovespec_top_level})
# Off inside another project, whose compiler may warn where ours do not.
option(GROOVESPEC_WARNINGS_AS_ERRORS "Fail the build on a compiler warning"
       ${_groovespec_top_level})
set(GROOVESPEC_SANITIZER "" CACHE STRING "Sanitizer to build with: empty, or asan")

if(GROOVESPEC_SANITIZER STREQUAL "")
  # no sanitizer
elseif(GROOVESPEC_SANITIZER STREQUAL "asan")
  if(MSVC)
    message(FATAL_ERROR "GROOVESPEC_SANITIZER=asan is not supported with MSVC")
  endif()
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer
                      -fno-sanitize-recover=undefined)
  add_link_options(-fsanitize=address,undefined -fno-omit-frame-pointer
                   -fno-sanitize-recover=undefined)
else()
  message(FATAL_ERROR
          "Unknown GROOVESPEC_SANITIZER '${GROOVESPEC_SANITIZER}'; use 'asan' or leave it empty")
endif()

add_library(groovespec STATIC src/pattern.cpp src/onsets.cpp src/evaluate.cpp src/moduli.cpp src/sieve.cpp)
add_library(groovespec::groovespec ALIAS groovespec)
target_include_directories(groovespec PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
# evaluate.h uses std::optional and std::variant, so a consumer needs C++17.
target_compile_features(groovespec PUBLIC cxx_std_17)

# groovespec_json holds the only JSON code in the project. An engine that builds
# patterns in code links groovespec alone.
add_library(groovespec_json STATIC src/json.cpp src/expression.cpp src/read.cpp src/capabilities.cpp
  src/perform.cpp src/chance.cpp)
add_library(groovespec::groovespec_json ALIAS groovespec_json)
target_link_libraries(groovespec_json PUBLIC groovespec)
target_include_directories(groovespec_json
  PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Warnings apply to this project's own targets only, never to a consumer's.
if(MSVC)
  set(_groovespec_warnings /W4 $<$<BOOL:${GROOVESPEC_WARNINGS_AS_ERRORS}>:/WX>)
else()
  # -Wshadow, because /W4 refuses a name that hides another and -Wextra does not.
  set(_groovespec_warnings -Wall -Wextra -Wpedantic -Wshadow
      $<$<BOOL:${GROOVESPEC_WARNINGS_AS_ERRORS}>:-Werror>)
endif()
target_compile_options(groovespec PRIVATE ${_groovespec_warnings})
target_compile_options(groovespec_json PRIVATE ${_groovespec_warnings})

if(GROOVESPEC_BUILD_TOOLS)
  add_subdirectory(tools/groovespec)
  if(EMSCRIPTEN)
    add_subdirectory(web)  # the library for JavaScript
  endif()
endif()

if(GROOVESPEC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
