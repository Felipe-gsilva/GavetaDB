cmake_minimum_required(VERSION 3.21)
project(gaveta VERSION 0.0.1 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Default to Debug on single-config generators (Makefiles, Ninja).
get_property(is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT is_multi_config AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(GAVETA_SANITIZE "Build Debug configurations with AddressSanitizer" ON)

# Warnings and sanitizers shared by every target.
add_library(gaveta_options INTERFACE)
if(MSVC)
    target_compile_options(gaveta_options INTERFACE /W4)
else()
    target_compile_options(gaveta_options INTERFACE
        -Wall -Wextra -Wpedantic
        $<$<CONFIG:Debug>:-g3>
    )
    if(GAVETA_SANITIZE AND NOT WIN32)
        target_compile_options(gaveta_options INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address -fno-omit-frame-pointer>)
        target_link_options(gaveta_options INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address>)
    endif()
endif()

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

# CONFIGURE_DEPENDS re-globs on every build, so new files are picked up
# without a manual reconfigure.
file(GLOB SRC_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
file(GLOB TEST_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.c")
file(GLOB_RECURSE MODULE_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/modules/*.c")

# Modules are built once as a static library shared by the app and the tests.
add_library(gaveta_lib STATIC ${MODULE_FILES})
target_include_directories(gaveta_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(gaveta_lib PUBLIC gaveta_options Threads::Threads)

add_executable(gaveta ${SRC_FILES})
target_link_libraries(gaveta PRIVATE gaveta_lib)

# Testing
enable_testing()

add_executable(gaveta_test ${TEST_FILES})
target_link_libraries(gaveta_test PRIVATE gaveta_lib)
# The tests are written with assert(); keep them alive in Release builds,
# where NDEBUG would otherwise turn every test into a no-op.
target_compile_options(gaveta_test PRIVATE -UNDEBUG)

# Run from the source root: the code uses paths relative to it (assets/...).
add_test(NAME gaveta_test
    COMMAND gaveta_test
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
