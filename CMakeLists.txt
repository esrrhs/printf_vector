cmake_minimum_required(VERSION 3.12)
project(printf_vector VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(printf_vector INTERFACE)
add_library(printf_vector::printf_vector ALIAS printf_vector)
target_include_directories(printf_vector INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(printf_vector INTERFACE cxx_std_11)

option(PRINTF_VECTOR_BUILD_EXAMPLE "Build example program" ON)
option(PRINTF_VECTOR_BUILD_TESTS "Build unit tests" ON)
option(PRINTF_VECTOR_SANITIZERS "Enable Address and UndefinedBehavior sanitizers (GCC/Clang)" OFF)

function(printf_vector_apply_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

function(printf_vector_apply_sanitizers target_name)
    if(PRINTF_VECTOR_SANITIZERS)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
            # Keep CMake 3.12 compatible: avoid target_link_options (3.13+).
            target_compile_options(${target_name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_libraries(${target_name} PRIVATE -fsanitize=address,undefined)
        else()
            message(WARNING "PRINTF_VECTOR_SANITIZERS is ON but sanitizers are not enabled for ${CMAKE_CXX_COMPILER_ID}")
        endif()
    endif()
endfunction()

if(PRINTF_VECTOR_BUILD_EXAMPLE)
    add_executable(printf_vector_example main.cpp)
    target_link_libraries(printf_vector_example PRIVATE printf_vector)
    printf_vector_apply_warnings(printf_vector_example)
    printf_vector_apply_sanitizers(printf_vector_example)
endif()

if(PRINTF_VECTOR_BUILD_TESTS)
    add_executable(printf_vector_tests test.cpp)
    target_link_libraries(printf_vector_tests PRIVATE printf_vector)
    printf_vector_apply_warnings(printf_vector_tests)
    printf_vector_apply_sanitizers(printf_vector_tests)
endif()

if(PRINTF_VECTOR_BUILD_EXAMPLE OR PRINTF_VECTOR_BUILD_TESTS)
    enable_testing()
    if(PRINTF_VECTOR_BUILD_EXAMPLE)
        add_test(NAME printf_vector_example COMMAND printf_vector_example)
    endif()
    if(PRINTF_VECTOR_BUILD_TESTS)
        add_test(NAME printf_vector_tests COMMAND printf_vector_tests)
    endif()
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS printf_vector EXPORT printf_vectorTargets)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)

install(EXPORT printf_vectorTargets
    FILE printf_vectorTargets.cmake
    NAMESPACE printf_vector::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/printf_vector
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/printf_vectorConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/printf_vectorConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/printf_vector
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/printf_vectorConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/printf_vectorConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/printf_vectorConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/printf_vector
)
