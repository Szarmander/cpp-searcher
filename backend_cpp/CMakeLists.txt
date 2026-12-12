cmake_minimum_required(VERSION 3.18)
project(searcher_backend VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 1. nlohmann/json (official single-header)
set(NLOHMANN_JSON_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/nlohmann_json/include")
set(NLOHMANN_JSON_HEADER "${NLOHMANN_JSON_INCLUDE_DIR}/nlohmann/json.hpp")
if(NOT EXISTS "${NLOHMANN_JSON_HEADER}")
    message(STATUS "Downloading nlohmann/json v3.11.3 single-header...")
    file(DOWNLOAD
        "https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp"
        "${NLOHMANN_JSON_HEADER}"
        STATUS NLOHMANN_DOWNLOAD_STATUS
        TLS_VERIFY ON
    )
    list(GET NLOHMANN_DOWNLOAD_STATUS 0 NLOHMANN_DOWNLOAD_CODE)
    if(NOT NLOHMANN_DOWNLOAD_CODE EQUAL 0)
        file(REMOVE "${NLOHMANN_JSON_HEADER}")
        message(FATAL_ERROR "Failed to download nlohmann/json.hpp: ${NLOHMANN_DOWNLOAD_STATUS}")
    endif()
endif()

add_library(nlohmann_json INTERFACE)
add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
target_include_directories(nlohmann_json INTERFACE "${NLOHMANN_JSON_INCLUDE_DIR}")

# 2. GoogleTest (direct download + extract — works identically on macOS APFS/exFAT, Linux & Windows)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

set(GTEST_DIR "${CMAKE_CURRENT_BINARY_DIR}/_deps/googletest")
set(GTEST_SRC_DIR "${GTEST_DIR}/googletest-1.15.2")
if(NOT EXISTS "${GTEST_SRC_DIR}/CMakeLists.txt")
    set(GTEST_ZIP "${GTEST_DIR}/v1.15.2.zip")
    file(MAKE_DIRECTORY "${GTEST_DIR}")
    message(STATUS "Downloading GoogleTest v1.15.2...")
    file(DOWNLOAD
        "https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip"
        "${GTEST_ZIP}"
        STATUS GTEST_DOWNLOAD_STATUS
        TLS_VERIFY ON
    )
    list(GET GTEST_DOWNLOAD_STATUS 0 GTEST_DOWNLOAD_CODE)
    if(NOT GTEST_DOWNLOAD_CODE EQUAL 0)
        file(REMOVE "${GTEST_ZIP}")
        message(FATAL_ERROR "Failed to download GoogleTest: ${GTEST_DOWNLOAD_STATUS}")
    endif()
    file(ARCHIVE_EXTRACT INPUT "${GTEST_ZIP}" DESTINATION "${GTEST_DIR}")
endif()

add_subdirectory("${GTEST_SRC_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/_deps/googletest-build" EXCLUDE_FROM_ALL)

find_package(Threads REQUIRED)

# Main executable (dodawajcie tutaj kolejne pliki .cpp w miarę rozwoju projektu)
add_executable(searcher_server
    src/main.cpp
)

target_include_directories(searcher_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(searcher_server PRIVATE
    nlohmann_json::nlohmann_json
    Threads::Threads
)

if(WIN32)
    target_link_libraries(searcher_server PRIVATE ws2_32)
    target_compile_definitions(searcher_server PRIVATE
        _WIN32_WINNT=0x0A00
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()

# Unit tests
enable_testing()
add_executable(searcher_tests
    tests/test_smoke.cpp
)
target_include_directories(searcher_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(searcher_tests PRIVATE
    nlohmann_json::nlohmann_json
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(searcher_tests)
