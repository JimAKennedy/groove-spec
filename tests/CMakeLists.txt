# SPDX-License-Identifier: Apache-2.0
include(FetchContent)
include(GoogleTest)

FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG 063de7e9578f82b369302001269680b4b1553359) # v1.18.0
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

file(GLOB GROOVESPEC_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_test.cpp)
if(TARGET groovespec_command)
  set(_groovespec_tested groovespec_command)  # brings the libraries with it
else()
  set(_groovespec_tested groovespec_json)
  list(FILTER GROOVESPEC_TEST_SOURCES EXCLUDE REGEX "/command[a-z_]*_test\\.cpp$")
endif()
add_executable(groovespec_tests ${GROOVESPEC_TEST_SOURCES})
target_link_libraries(groovespec_tests PRIVATE ${_groovespec_tested} GTest::gtest_main)
# The tests reach the internal parser (src/json.h) here.
target_include_directories(groovespec_tests PRIVATE ${PROJECT_SOURCE_DIR}/src)
# Fixtures are read from the source tree, wherever ctest runs from.
target_compile_definitions(groovespec_tests PRIVATE
  GROOVESPEC_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
target_compile_options(groovespec_tests PRIVATE ${_groovespec_warnings})
if(EMSCRIPTEN)
  # The tests run under node, read fixtures from the disk, and throw; the library
  # does not throw.
  target_compile_options(groovespec_tests PRIVATE -fexceptions)
  target_link_options(groovespec_tests PRIVATE -fexceptions -sNODERAWFS=1
                      -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=1)
endif()
gtest_discover_tests(groovespec_tests)

if(TARGET groovespec_web)
  set(_web ${PROJECT_SOURCE_DIR}/web/test)
  set(_node ${CMAKE_CROSSCOMPILING_EMULATOR})
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
  # Not Python3::Interpreter: a target is taken for a cross-compiled program, and run by node.
  add_test(NAME Web.Module COMMAND ${_node} --test ${_web}/module.mjs)
  add_test(NAME Web.EveryCaseInNode
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/compare_web.py node ${_node}
      ${GROOVESPEC_WEB_MODULE})
  add_test(NAME Web.EveryCaseInChrome
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/compare_web.py chrome
      ${GROOVESPEC_WEB_MODULE})
  add_test(NAME Web.Example COMMAND ${_node} ${_web}/example.mjs)
  set_tests_properties(Web.Module Web.Example PROPERTIES
    ENVIRONMENT "GROOVESPEC_MODULE=${GROOVESPEC_WEB_MODULE}")
endif()

if(EMSCRIPTEN)
  return()  # the consumer projects below would be built by the host's compiler
endif()

add_test(NAME Consumer.LinksFromSubdirectory
  COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
    ${PROJECT_SOURCE_DIR}/tests/consumer ${CMAKE_BINARY_DIR}/consumer
    --build-generator ${CMAKE_GENERATOR}
    --build-config $<CONFIG>
    --build-options -DGROOVESPEC_SOURCE=${PROJECT_SOURCE_DIR}
    --test-command consumer)

add_test(NAME Consumer.JsonLinksFromSubdirectory
  COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
    ${PROJECT_SOURCE_DIR}/tests/consumer ${CMAKE_BINARY_DIR}/consumer_json
    --build-generator ${CMAKE_GENERATOR}
    --build-config $<CONFIG>
    --build-options -DGROOVESPEC_SOURCE=${PROJECT_SOURCE_DIR}
    --test-command consumer_json)

if(TARGET groovespec_program)
  find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
  add_test(NAME Command.RunsAsAProgram
    COMMAND Python3::Interpreter ${PROJECT_SOURCE_DIR}/tools/check_command.py
      $<TARGET_FILE:groovespec_program>)
endif()
