# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.16)
project(ale_address LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra)

add_library(address src/address.cpp)
target_include_directories(address PUBLIC src)

add_executable(ale-address src/main.cpp)
target_link_libraries(ale-address PRIVATE address)

include(CTest)
if(BUILD_TESTING)
  add_executable(test_address tests/test_address.cpp)
  target_link_libraries(test_address PRIVATE address)
  add_test(NAME address COMMAND test_address)
  add_test(NAME tool COMMAND ${CMAKE_COMMAND}
    -DTOOL=$<TARGET_FILE:ale-address> -DWORK=${CMAKE_CURRENT_BINARY_DIR}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/tool_test.cmake)

  find_package(Python3 3.12 COMPONENTS Interpreter)
  if(Python3_Interpreter_FOUND)
    add_test(NAME layer_check_tests
      COMMAND ${Python3_EXECUTABLE} -IB -m unittest discover -s tests
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME layers
      COMMAND ${Python3_EXECUTABLE} -IB ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_layers.py)
    # The layer check tests write fixtures to the temp directory.
    set_tests_properties(layer_check_tests PROPERTIES
      ENVIRONMENT TMPDIR=${CMAKE_CURRENT_BINARY_DIR})
  endif()
endif()
