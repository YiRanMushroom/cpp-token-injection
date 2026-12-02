# One generator source (generators.hpp), three ways:
#   mock_test      -DMETALIB_BACKEND=mock: unit test, the reflections come from a hand-built model
#   app_consteval  -DMETALIB_BACKEND=consteval: the compiler runs the generators while compiling app.cpp
#   app_native     -DMETALIB_BACKEND=native: the compiler calls them in the shared library generators_native
#                  through std::meta::native_call
#   same_code      both ways in one translation unit, the token sequences compared by static_assert
#
# The native part needs a compiler with the structured native interface (token_injection_native.h) and the
# directory of that header: -DTOKEN_INJECTION_INCLUDE=<gcc>/contrib/token-injection/include. Without it only
# mock_test and app_consteval are built.

cmake_minimum_required(VERSION 3.25)
project(metalib_dual_example CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(TOKEN_INJECTION_INCLUDE "" CACHE PATH "directory of token_injection_native.h and .hpp")

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/../.. metalib)

include(FetchContent)
FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.16.1
        GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(Catch2)

# the compiler's own libstdc++ as run path, for the programs and for the library the compiler loads
execute_process(COMMAND ${CMAKE_CXX_COMPILER} ${CMAKE_CXX_FLAGS} -print-file-name=libstdc++.so
        OUTPUT_VARIABLE libstdcxx OUTPUT_STRIP_TRAILING_WHITESPACE)
cmake_path(GET libstdcxx PARENT_PATH libstdcxx_dir)
set(CMAKE_BUILD_RPATH "${libstdcxx_dir}")

enable_testing()

add_executable(mock_test mock_test.cpp)
target_link_libraries(mock_test PRIVATE metalib::metalib Catch2::Catch2WithMain)
target_compile_definitions(mock_test PRIVATE METALIB_BACKEND=mock)
add_test(NAME mock_test COMMAND mock_test)

set(expected_output
    "shape: 8 2.5\ncolor: red green blue \\(3\\)\n--- accessors\\(Shape\\)\n\\^\\^geo::Inner const& get_in\\(\\)")

add_executable(app_consteval app.cpp)
target_link_libraries(app_consteval PRIVATE metalib::metalib)
target_compile_options(app_consteval PRIVATE -ftoken-injection)
target_compile_definitions(app_consteval PRIVATE METALIB_BACKEND=consteval)
add_test(NAME app_consteval COMMAND app_consteval)
set_tests_properties(app_consteval PROPERTIES PASS_REGULAR_EXPRESSION "${expected_output}")

if(TOKEN_INJECTION_INCLUDE)
    list(APPEND CMAKE_MODULE_PATH "${TOKEN_INJECTION_INCLUDE}/../cmake")
    include(NativeMacros)

    # run-time code loaded by the compiler: metalib (its own kinds still need -freflection) on the native backend
    add_library(generators_native MODULE generators_native.cpp)
    target_link_libraries(generators_native PRIVATE metalib::metalib)
    target_include_directories(generators_native PRIVATE ${TOKEN_INJECTION_INCLUDE})
    target_compile_definitions(generators_native PRIVATE METALIB_BACKEND=native)

    add_executable(app_native app.cpp)
    target_include_directories(app_native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../src/lib/include
            ${TOKEN_INJECTION_INCLUDE})
    target_compile_options(app_native PRIVATE -freflection -ftoken-injection)
    target_compile_definitions(app_native PRIVATE METALIB_BACKEND=native)
    target_native_macros(app_native PRIVATE generators_native)
    add_test(NAME app_native COMMAND app_native)
    set_tests_properties(app_native PROPERTIES PASS_REGULAR_EXPRESSION "${expected_output}")

    # the same output, byte for byte
    add_test(NAME same_output COMMAND ${CMAKE_COMMAND} -DA=$<TARGET_FILE:app_consteval> -DB=$<TARGET_FILE:app_native>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/compare_outputs.cmake)

    add_executable(same_code same_code.cpp)
    target_link_libraries(same_code PRIVATE metalib::metalib)
    target_include_directories(same_code PRIVATE ${TOKEN_INJECTION_INCLUDE})
    target_compile_options(same_code PRIVATE -ftoken-injection)
    target_native_macros(same_code PRIVATE generators_native)
    add_test(NAME same_code COMMAND same_code)
endif()
