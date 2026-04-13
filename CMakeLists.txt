cmake_minimum_required(VERSION 3.14)
project(as-func-metadata LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_BUILD_TYPE RelWithDebInfo)

# Build AngelScript as a static library
add_subdirectory(angelscript/projects/cmake)

# Build tests
add_subdirectory(tests)
