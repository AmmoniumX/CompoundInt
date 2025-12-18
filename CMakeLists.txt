cmake_minimum_required(VERSION 3.23)

project(CompoundInt VERSION 1.0 LANGUAGES CXX)

add_executable(CompoundInt)

target_compile_features(CompoundInt PRIVATE cxx_std_23)

include(FetchContent)
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.12
)
FetchContent_MakeAvailable(doctest)

if(MSVC)
    target_compile_options(CompoundInt PRIVATE /W4 /WX /EHsc /utf-8)
else()
    target_compile_options(CompoundInt PRIVATE -Wall -Wextra -Wpedantic -march=native)
endif()

target_sources(CompoundInt 
    PRIVATE 
        main.cpp
)

target_sources(CompoundInt
    PUBLIC
        FILE_SET HEADERS
        FILES 
            CompoundInt.hpp
)

target_link_libraries(CompoundInt PRIVATE doctest::doctest)

enable_testing()
add_test(NAME CompoundIntTests COMMAND CompoundInt)
