cmake_minimum_required(VERSION 3.20)
project(delayed_messenger LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

# SQLite is linked as a ready library:
# 1. the development package (brew, libsqlite3-dev);
# 2. the runtime library alone, with sqlite3.h from third_party;
# 3. otherwise the official amalgamation is downloaded and built here.
find_package(SQLite3 QUIET)
if(SQLite3_FOUND)
    # CMake before 3.28 names the imported target SQLite::SQLite3.
    if(TARGET SQLite3::SQLite3)
        set(SQLITE_TARGET SQLite3::SQLite3)
    else()
        set(SQLITE_TARGET SQLite::SQLite3)
    endif()
    set(SQLITE_SOURCE "system package ${SQLite3_VERSION}")
else()
    find_library(SQLITE_RUNTIME NAMES sqlite3 libsqlite3.so.0)
    if(SQLITE_RUNTIME)
        set(SQLITE_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/sqlite)
        file(WRITE ${CMAKE_BINARY_DIR}/sqlite_version.c
            "#include <sqlite3.h>\n#include <stdio.h>\n"
            "int main(void) { return puts(sqlite3_libversion()) < 0; }\n")
        try_run(SQLITE_RUNS SQLITE_LINKS ${CMAKE_BINARY_DIR}/sqlite_version
            ${CMAKE_BINARY_DIR}/sqlite_version.c
            CMAKE_FLAGS -DINCLUDE_DIRECTORIES=${SQLITE_HEADERS}
            LINK_LIBRARIES ${SQLITE_RUNTIME}
            RUN_OUTPUT_VARIABLE SQLITE_VERSION)
        if(SQLITE_LINKS AND SQLITE_RUNS EQUAL 0)
            string(STRIP "${SQLITE_VERSION}" SQLITE_VERSION)
            add_library(sqlite_runtime UNKNOWN IMPORTED)
            set_target_properties(sqlite_runtime PROPERTIES
                IMPORTED_LOCATION ${SQLITE_RUNTIME}
                INTERFACE_INCLUDE_DIRECTORIES ${SQLITE_HEADERS})
            set(SQLITE_TARGET sqlite_runtime)
            set(SQLITE_SOURCE "runtime library ${SQLITE_RUNTIME} ${SQLITE_VERSION}")
        endif()
    endif()
endif()
if(NOT SQLITE_TARGET)
    include(FetchContent)
    FetchContent_Declare(sqlite_amalgamation
        URL https://www.sqlite.org/2025/sqlite-amalgamation-3500400.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(sqlite_amalgamation)
    add_library(sqlite3 STATIC ${sqlite_amalgamation_SOURCE_DIR}/sqlite3.c)
    target_include_directories(sqlite3 PUBLIC ${sqlite_amalgamation_SOURCE_DIR})
    target_compile_definitions(sqlite3 PRIVATE SQLITE_THREADSAFE=1
        SQLITE_OMIT_LOAD_EXTENSION)
    target_link_libraries(sqlite3 PRIVATE Threads::Threads)
    set(SQLITE_TARGET sqlite3)
    set(SQLITE_SOURCE "amalgamation 3.50.4 built from source")
endif()
message(STATUS "SQLite: ${SQLITE_SOURCE}")

file(GLOB_RECURSE PKG CONFIGURE_DEPENDS pkg/*.cpp)
file(GLOB_RECURSE MODELS CONFIGURE_DEPENDS internal/models/*.cpp)
file(GLOB_RECURSE SERVICE CONFIGURE_DEPENDS internal/service/*.cpp)
file(GLOB_RECURSE ADAPTERS CONFIGURE_DEPENDS internal/adapters/*.cpp)
file(GLOB_RECURSE CONTROLLER CONFIGURE_DEPENDS internal/controller/*.cpp)
file(GLOB_RECURSE APPLICATION CONFIGURE_DEPENDS internal/application/*.cpp)

add_library(messenger STATIC ${PKG} ${MODELS} ${SERVICE} ${ADAPTERS}
    ${CONTROLLER} ${APPLICATION})
target_include_directories(messenger PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/internal ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(messenger PUBLIC -Wall -Wextra -Wpedantic)
target_link_libraries(messenger PUBLIC Threads::Threads ${SQLITE_TARGET})
# The build log names the chosen SQLite even when the configure output is hidden.
add_custom_command(TARGET messenger POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "SQLite: ${SQLITE_SOURCE}" VERBATIM)

foreach(program server client bench)
    add_executable(${program} cmd/${program}/main.cpp)
    target_link_libraries(${program} PRIVATE messenger)
endforeach()

# Tests are built when GoogleTest with GoogleMock is installed, so the svacer
# pipeline builds the project without it.
find_package(GTest QUIET)
if(GTest_FOUND AND TARGET GTest::gmock)
    enable_testing()
    file(GLOB_RECURSE TESTS CONFIGURE_DEPENDS tests/*.cpp)
    add_executable(tests ${TESTS})
    target_include_directories(tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tests PRIVATE messenger GTest::gmock GTest::gtest_main)
    add_test(NAME tests COMMAND tests)
endif()
