cmake_minimum_required(VERSION 3.20)
project(osweb VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(DOCTEST_WITH_TESTS OFF CACHE BOOL "" FORCE)
set(DOCTEST_WITH_MAIN_IN_STATIC_LIB OFF CACHE BOOL "" FORCE)
set(DOCTEST_NO_INSTALL ON CACHE BOOL "" FORCE)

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
  src/config.cpp
  src/http/mime.cpp
  src/http/date.cpp
  src/http/parser.cpp
  src/http/response.cpp
  src/platform/socket_ops.cpp
  src/platform/sendfile_ops.cpp
  src/platform/eventfd_ops.cpp
  src/net/listener.cpp
  src/net/connection_io.cpp
  src/fs/path_resolver.cpp
  src/cache/lru_cache.cpp
  src/core/sem_queue.cpp
  src/core/scheduler_policy.cpp
  src/core/shutdown.cpp
  src/core/thread_pool.cpp
  src/core/serve_connection.cpp
  src/core/server_modes.cpp
  src/log/async_logger.cpp
)
target_include_directories(osweb_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(osweb_core PUBLIC pthread)
target_compile_definitions(osweb_core PRIVATE OSWEB_VERSION="${PROJECT_VERSION}")
osweb_warnings(osweb_core)

add_executable(osweb src/main.cpp)
target_link_libraries(osweb PRIVATE osweb_core)
osweb_warnings(osweb)

install(TARGETS osweb RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(DIRECTORY www/ DESTINATION "${CMAKE_INSTALL_DATADIR}/osweb/www")

add_executable(osweb_tests
  tests/unit/test_main.cpp
  tests/unit/smoke_test.cpp
  tests/unit/fd_test.cpp
  tests/unit/result_test.cpp
  tests/unit/clock_test.cpp
  tests/unit/parser_test.cpp
  tests/unit/mime_test.cpp
  tests/unit/path_resolver_test.cpp
  tests/unit/scheduler_test.cpp
  tests/unit/bounded_queue_test.cpp
)
target_link_libraries(osweb_tests PRIVATE osweb_core)
target_include_directories(osweb_tests PRIVATE "${CMAKE_SOURCE_DIR}/tests/unit")
target_include_directories(osweb_tests SYSTEM PRIVATE "${doctest_SOURCE_DIR}")
osweb_warnings(osweb_tests)

enable_testing()
add_test(NAME unit COMMAND osweb_tests WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_FOUND)
  add_test(
    NAME integration_http
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/integration/test_http.py"
            "$<TARGET_FILE:osweb>" "${CMAKE_SOURCE_DIR}/www"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  )
  set_tests_properties(integration_http PROPERTIES
    ENVIRONMENT "OSWEB_PORT=18080"
  )
else()
  message(STATUS "Python3 not found; integration tests are skipped")
endif()

option(OSWEB_FUZZ "Build libFuzzer harness (Clang only)" OFF)
if(OSWEB_FUZZ)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "OSWEB_FUZZ requires Clang")
  endif()
  add_executable(fuzz_parser tests/fuzz/fuzz_parser.cpp)
  target_link_libraries(fuzz_parser PRIVATE osweb_core)
  target_compile_options(fuzz_parser PRIVATE -fsanitize=fuzzer,address,undefined)
  target_link_options(fuzz_parser PRIVATE -fsanitize=fuzzer,address,undefined)
  osweb_warnings(fuzz_parser)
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