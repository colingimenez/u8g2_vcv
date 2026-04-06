cmake_minimum_required(VERSION 3.16)
project(u8g2_vcv)

set(CMAKE_CXX_STANDARD 17)

add_library(u8g2_vcv STATIC
    src/U8G2Widget.cpp
    src/SSD1306Board.cpp
    src/u8g2_fonts.cpp
)

target_include_directories(u8g2_vcv PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# When consumed via add_subdirectory() in a VCV Rack plugin project,
# link against the RackSDK INTERFACE target for include paths.
if (TARGET RackSDK)
    target_link_libraries(u8g2_vcv PUBLIC RackSDK)
endif ()
