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

file(GLOB GROOVESPEC_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
add_library(groovespec STATIC ${GROOVESPEC_SOURCES})
add_library(groovespec::groovespec ALIAS groovespec)
target_include_directories(groovespec PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

# Warnings apply to this project's own targets only, never to a consumer's.
if(MSVC)
  target_compile_options(groovespec PRIVATE /W4 /WX)
else()
  target_compile_options(groovespec PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(GROOVESPEC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
