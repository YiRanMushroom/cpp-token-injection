FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.16.1
        GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)

# MinGW runtime DLLs on PATH for test discovery and CTest
set(dl_paths)
if(MINGW)
    cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH dl_paths)
endif()
# Compiler's own libstdc++ directory as run path elsewhere
set(libstdcxx_dir)
if(NOT MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libstdc++.so
            OUTPUT_VARIABLE libstdcxx OUTPUT_STRIP_TRAILING_WHITESPACE)
    cmake_path(GET libstdcxx PARENT_PATH libstdcxx_dir)
endif()

# One executable per test file: the files define unrelated test types with the same names
function(metalib_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE metalib::metalib Catch2::Catch2WithMain)
    target_auto_header_units(${name})
    if(libstdcxx_dir)
        set_target_properties(${name} PROPERTIES BUILD_RPATH "${libstdcxx_dir}")
    endif()
    catch_discover_tests(${name} DL_PATHS ${dl_paths} TEST_PREFIX "${name}: ")
endfunction()

set(metalib_test_sources
        ability_set_test.cpp
        ability_test.cpp
        cache_test.cpp
        class_test.cpp
        enumerator_test.cpp
        flatten_test.cpp
        identifier_test.cpp
        kinds_test.cpp
        message_test.cpp
        meta_result_runtime_test.cpp
        misc_test.cpp
        namespace_test.cpp
        nested_type_test.cpp
        reflect_test.cpp
        template_test.cpp
        type_test.cpp
)

foreach(source IN LISTS metalib_test_sources)
    cmake_path(GET source STEM name)
    metalib_add_test(${name} ${source})
endforeach()

# identifier checks again with the path for compilers without std::meta::exception
metalib_add_test(identifier_no_meta_exception_test identifier_test.cpp)
target_compile_definitions(identifier_no_meta_exception_test PRIVATE METALIB_HAS_META_EXCEPTION=0)

# dual mode: the example generators (examples/dual) and metalib's kinds at run time, on the mock backend
add_executable(dual_mock_test ${PROJECT_SOURCE_DIR}/examples/dual/mock_test.cpp)
target_link_libraries(dual_mock_test PRIVATE metalib::metalib Catch2::Catch2WithMain)
target_compile_definitions(dual_mock_test PRIVATE METALIB_BACKEND=mock)
if(libstdcxx_dir)
    set_target_properties(dual_mock_test PROPERTIES BUILD_RPATH "${libstdcxx_dir}")
endif()
catch_discover_tests(dual_mock_test DL_PATHS ${dl_paths} TEST_PREFIX "dual_mock_test: ")

# the generated named module, without header units: every check is a static_assert in the importing file
if(TARGET metalib_module)
    add_executable(module_test module_test.cpp)
    target_link_libraries(module_test PRIVATE metalib::module)
    add_test(NAME "module_test: import metalib" COMMAND module_test)
    if(dl_paths)
        set_tests_properties("module_test: import metalib" PROPERTIES
                ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${dl_paths}")
    endif()
endif()

# the module interface generator, applied to a small namespace tree: every check is a static_assert
add_executable(codegen_test codegen_test.cpp)
target_link_libraries(codegen_test PRIVATE metalib::metalib)
target_compile_definitions(codegen_test PRIVATE METALIB_CODEGEN)
add_test(NAME "codegen_test: module interfaces" COMMAND codegen_test)
if(dl_paths)
    set_tests_properties("codegen_test: module interfaces" PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${dl_paths}")
endif()
