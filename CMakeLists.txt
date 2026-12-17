cmake_minimum_required(VERSION 3.20)
project(route_planner CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)
# Header-only: SOURCE_SUBDIR points at a folder with no CMakeLists, so their own builds are skipped.
FetchContent_Declare(protozero
  URL https://github.com/mapbox/protozero/archive/refs/tags/v1.8.2.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR include)
FetchContent_Declare(libosmium
  URL https://github.com/osmcode/libosmium/archive/refs/tags/v2.23.1.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE SOURCE_SUBDIR include)
FetchContent_MakeAvailable(protozero libosmium)
find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

add_library(route_core src/geo.cpp src/osm_parser.cpp src/graph.cpp src/graph_io.cpp)
target_include_directories(route_core PUBLIC include)
target_include_directories(route_core SYSTEM PRIVATE
  ${protozero_SOURCE_DIR}/include ${libosmium_SOURCE_DIR}/include)
target_link_libraries(route_core PRIVATE ZLIB::ZLIB Threads::Threads)

add_executable(route_planner src/main.cpp)
target_link_libraries(route_planner route_core)

FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(route_tests tests/geo_test.cpp tests/osm_parser_test.cpp tests/graph_test.cpp tests/graph_io_test.cpp)
target_link_libraries(route_tests route_core GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(route_tests)
