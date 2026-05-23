cmake_minimum_required(VERSION 3.20)

project(gassets VERSION 0.1.0 LANGUAGES CXX)

option(GASSETS_STRICT "Enable strict compiler warnings" ON)
option(GASSETS_WARN_AS_ERROR "Treat warnings as errors" OFF)
option(GASSETS_BUILD_EXAMPLES "Build example programs" ON)
option(GASSETS_BUILD_TESTS "Build test programs" ON)
set(GASSETS_GSEXP_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../gsexp"
    CACHE PATH "Path to a gsexp source tree when gsexp::gsexp is not already available")

if(NOT TARGET gsexp::gsexp)
    if(EXISTS "${GASSETS_GSEXP_SOURCE_DIR}/CMakeLists.txt")
        set(GSEXP_BUILD_EXAMPLES OFF CACHE BOOL "Build gsexp examples" FORCE)
        set(GSEXP_BUILD_TESTS OFF CACHE BOOL "Build gsexp tests" FORCE)
        set(GSEXP_BUILD_BENCHMARKS OFF CACHE BOOL "Build gsexp benchmarks" FORCE)
        add_subdirectory("${GASSETS_GSEXP_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/_deps/gsexp")
    else()
        message(FATAL_ERROR
            "gsexp::gsexp target was not found and GASSETS_GSEXP_SOURCE_DIR does not point "
            "to a gsexp source tree: ${GASSETS_GSEXP_SOURCE_DIR}")
    endif()
endif()

add_library(gassets
    src/file_info.cpp
    src/hash.cpp
    src/manifest.cpp
    src/registry.cpp
    src/types.cpp
)

add_library(gassets::gassets ALIAS gassets)

target_include_directories(gassets
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(gassets PUBLIC cxx_std_20)
target_link_libraries(gassets PUBLIC gsexp::gsexp)

function(gassets_apply_warnings target_name)
    if(NOT GASSETS_STRICT)
        return()
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
        if(GASSETS_WARN_AS_ERROR)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wconversion
            -Wshadow
        )
        if(GASSETS_WARN_AS_ERROR)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

gassets_apply_warnings(gassets)

if(GASSETS_BUILD_EXAMPLES)
    add_executable(gassets_demo examples/gassets_demo.cpp)
    target_link_libraries(gassets_demo PRIVATE gassets::gassets)
    target_compile_features(gassets_demo PRIVATE cxx_std_20)
    gassets_apply_warnings(gassets_demo)
endif()

if(GASSETS_BUILD_TESTS)
    enable_testing()

    add_executable(gassets_tests tests/gassets_tests.cpp)
    target_link_libraries(gassets_tests PRIVATE gassets::gassets)
    target_compile_features(gassets_tests PRIVATE cxx_std_20)
    gassets_apply_warnings(gassets_tests)

    add_test(NAME gassets_tests COMMAND gassets_tests)
endif()
