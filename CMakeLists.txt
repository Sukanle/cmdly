cmake_minimum_required(VERSION 4.0)
project(cmdly VERSION 1.0)

find_package(fmt REQUIRED)

set(CMAKE_MODULE_PATH "${CMAKE_MODULE_PATH};${CMAKE_CURRENT_SOURCE_DIR}/cmake")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(BUILD_TESTING)
    enable_testing()
endif()

# The library is built as a shared object and, unlike MinGW, MSVC does not
# export symbols by default. Generate an export list automatically so that the
# examples and tests can link against the DLL.
if(MSVC)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
    # fmt requires UTF-8 sources and cmdly uses a few CRT functions MSVC flags
    # as deprecated (e.g. sscanf in cmdly/cursor.h).
    add_compile_options(/utf-8)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

add_subdirectory(libcmdly)

if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

file(CREATE_LINK ${CMAKE_BINARY_DIR}/compile_commands.json ${CMAKE_BINARY_DIR}/../compile_commands.json SYMBOLIC)
