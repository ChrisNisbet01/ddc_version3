cmake_minimum_required(VERSION 3.14)
project(ddc VERSION 1.0.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(DDC_NAMESPACE "ddc" CACHE STRING "Namespace prefix for public symbols")

option(DDC_BUILD_TESTS    "Build tests"    ON)
option(DDC_BUILD_EDITOR   "Build terminal editor" OFF)

option(DDC_SERIALIZER_RAW      "Build raw binary serializer"  ON)
option(DDC_SERIALIZER_PROTOBUF "Build protobuf serializer"    OFF)
option(DDC_SERIALIZER_JSON     "Build JSON serializer"        OFF)

add_subdirectory(src)

if(DDC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()
