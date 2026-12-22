# SPDX-License-Identifier: Apache-2.0
# A separate project that takes groovespec as a subdirectory, as Poly would.
cmake_minimum_required(VERSION 3.16)
project(groovespec_consumer LANGUAGES CXX)

add_subdirectory(${GROOVESPEC_SOURCE} groovespec)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE groovespec::groovespec)
