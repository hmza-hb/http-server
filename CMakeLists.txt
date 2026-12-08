cmake_minimum_required(VERSION 3.20)
project(osweb LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
set(DOCTEST_WITH_MAIN_IN_STATIC_LIB OFF CACHE BOOL "" FORCE)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)

# doctest v2.4.11 declares a CMake minimum that CMake 4 no longer accepts.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

include(FetchContent)
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
)
FetchContent_MakeAvailable(doctest)

function(osweb_warnings target)
  target_compile_options("${target}" PRIVATE -Wall -Wextra -Wpedantic -Werror)
endfunction()

add_library(osweb_core
  src/common/fd.cpp
  src/common/clock.cpp
)
target_include_directories(osweb_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
osweb_warnings(osweb_core)

add_executable(osweb src/main.cpp)
target_link_libraries(osweb PRIVATE osweb_core)
osweb_warnings(osweb)

add_executable(osweb_tests
  tests/unit/test_main.cpp
  tests/unit/smoke_test.cpp
  tests/unit/fd_test.cpp
  tests/unit/result_test.cpp
  tests/unit/clock_test.cpp
)
target_link_libraries(osweb_tests PRIVATE osweb_core)
target_include_directories(osweb_tests SYSTEM PRIVATE "${doctest_SOURCE_DIR}")
osweb_warnings(osweb_tests)

enable_testing()
add_test(NAME unit COMMAND osweb_tests)

find_package(Python3 COMPONENTS Interpreter QUIET)
if(NOT Python3_FOUND)
  message(STATUS "Python3 not found; integration tests are skipped")
endif()

find_program(OSWEB_CLANG_FORMAT clang-format)
if(OSWEB_CLANG_FORMAT)
  file(GLOB_RECURSE OSWEB_FORMAT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.hpp")
  add_custom_target(
    format
    COMMAND "${OSWEB_CLANG_FORMAT}" -i ${OSWEB_FORMAT_SOURCES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Format C++ sources"
    VERBATIM
  )
endif()
