# SPDX-License-Identifier: Apache-2.0
# A separate project that takes groovespec as a subdirectory, as Poly would.
cmake_minimum_required(VERSION 3.16)
project(groovespec_consumer LANGUAGES CXX)

add_subdirectory(${GROOVESPEC_SOURCE} groovespec)

# Here groovespec is not the top-level project, so its warnings must not be fatal.
if(GROOVESPEC_WARNINGS_AS_ERRORS)
  message(FATAL_ERROR "GROOVESPEC_WARNINGS_AS_ERRORS is on inside another project")
endif()
# Nor does it build the command, which is for this repository's own users.
if(TARGET groovespec_command)
  message(FATAL_ERROR "the groovespec command is built inside another project")
endif()
# evaluate.h needs C++17, so linking groovespec alone must ask for it.
get_target_property(features groovespec INTERFACE_COMPILE_FEATURES)
if(NOT "cxx_std_17" IN_LIST features)
  message(FATAL_ERROR "groovespec does not require C++17 of its consumers")
endif()

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE groovespec::groovespec)

add_executable(consumer_json json_main.cpp)
target_link_libraries(consumer_json PRIVATE groovespec::groovespec_json)
