# SPDX-License-Identifier: Apache-2.0
# The library for JavaScript: groovespec.mjs, which is written by hand, and beside it
# groovespec-wasm.mjs, which is made here and has the WebAssembly inside it.
add_executable(groovespec_web binding.cpp)
set_target_properties(groovespec_web PROPERTIES OUTPUT_NAME groovespec-wasm SUFFIX .mjs)
target_link_libraries(groovespec_web PRIVATE groovespec_command)
target_compile_options(groovespec_web PRIVATE ${_groovespec_warnings})
target_link_options(groovespec_web PRIVATE --no-entry -sMODULARIZE=1 -sEXPORT_ES6=1
  -sSINGLE_FILE=1 -sENVIRONMENT=web,worker,node -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1
  -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8)

add_custom_target(groovespec_web_module ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_CURRENT_SOURCE_DIR}/groovespec.mjs
    ${CMAKE_CURRENT_BINARY_DIR}/groovespec.mjs)
set(GROOVESPEC_WEB_MODULE ${CMAKE_CURRENT_BINARY_DIR}/groovespec.mjs PARENT_SCOPE)
