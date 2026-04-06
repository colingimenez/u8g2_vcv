cmake_minimum_required(VERSION 3.16)
project(u8g2_vcv_tests)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.2
)
FetchContent_MakeAvailable(Catch2)

add_executable(u8g2_vcv_tests
    test_primitives.cpp
    test_state.cpp
    test_bitmaps.cpp
    test_shapes.cpp
    test_fonts.cpp
    test_buttons.cpp
    ../src/U8G2Widget.cpp
    ../src/u8g2_fonts.cpp
)

# Test stubs directory comes FIRST so our rack.hpp is found before any real one
target_include_directories(u8g2_vcv_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}     # rack.hpp stub, test_helpers.h
    ${CMAKE_CURRENT_SOURCE_DIR}/../include  # U8G2Widget.h, U8g2lib.h, Print.h, u8g2_fonts.h
)

target_link_libraries(u8g2_vcv_tests PRIVATE Catch2::Catch2WithMain)

include(CTest)
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(u8g2_vcv_tests)
