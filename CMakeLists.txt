cmake_minimum_required(VERSION 3.16)
project(stereo-deghost VERSION 2.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_TESTING "Build stereo-deghost tests" ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(libsgi CONFIG QUIET)
if(NOT TARGET libsgi::sgi)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../libsgi/CMakeLists.txt")
        set(LIBSGI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../libsgi" "${CMAKE_CURRENT_BINARY_DIR}/_deps/libsgi" EXCLUDE_FROM_ALL)
    else()
        message(FATAL_ERROR "libsgi not found via find_package and ../libsgi does not exist.")
    endif()
endif()

find_package(libdpx CONFIG QUIET)
if(NOT TARGET libdpx::dpx)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../libdpx/CMakeLists.txt")
        set(LIBDPX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../libdpx" "${CMAKE_CURRENT_BINARY_DIR}/_deps/libdpx" EXCLUDE_FROM_ALL)
    else()
        message(FATAL_ERROR "libdpx not found via find_package and ../libdpx does not exist.")
    endif()
endif()

add_library(3dprocess_core STATIC
    src/image_io.cpp
    src/processor.cpp
    src/cli.cpp
)
target_include_directories(3dprocess_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(3dprocess_core PUBLIC libsgi::sgi libdpx::dpx)

add_executable(stereo-deghost src/main.cpp)
target_link_libraries(stereo-deghost PRIVATE 3dprocess_core)

foreach(tgt 3dprocess_core stereo-deghost)
    if(MSVC)
        target_compile_options(${tgt} PRIVATE /W4)
    else()
        target_compile_options(${tgt} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

if(BUILD_TESTING)
    enable_testing()
    add_executable(test_stereo_deghost tests/test_processor.cpp)
    target_link_libraries(test_stereo_deghost PRIVATE 3dprocess_core)
    if(MSVC)
        target_compile_options(test_stereo_deghost PRIVATE /W4)
    else()
        target_compile_options(test_stereo_deghost PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_stereo_deghost COMMAND test_stereo_deghost)
endif()
