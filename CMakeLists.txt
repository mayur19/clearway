cmake_minimum_required(VERSION 3.20)
project(clearway LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Generated geometry must be bit-identical on every platform, so no fused
# multiply-add contraction anywhere.
add_compile_options(-Wall -Wextra -ffp-contract=off)

add_library(clearway_core STATIC
  src/common/json.cpp
  src/model/element.cpp
  src/model/shapes.cpp
  src/geom/convex.cpp
  src/mesh/cwm.cpp
  src/gen/gen.cpp
  src/ref/reference.cpp
  src/score/score.cpp
  src/track/track.cpp
  src/exchange/exchange.cpp
  src/bvh/bvh.cpp
  src/engine/engine.cpp
  src/rules/rules.cpp
  src/server/http.cpp
)
target_include_directories(clearway_core PUBLIC src)

foreach(tool cwgen cwref cwcheck cwscore cwtrack cwround cwbars cwbench clearwayd)
  add_executable(${tool} tools/${tool}.cpp)
  target_link_libraries(${tool} PRIVATE clearway_core)
endforeach()

add_executable(clearway_tests
  tests/test_main.cpp
  tests/test_shapes.cpp
  tests/test_convex.cpp
  tests/test_mesh.cpp
  tests/test_gen.cpp
  tests/test_reference.cpp
  tests/test_score.cpp
  tests/test_track.cpp
  tests/test_stubs.cpp
  tests/test_tasks.cpp
)
target_link_libraries(clearway_tests PRIVATE clearway_core)
target_compile_definitions(clearway_tests PRIVATE CLEARWAY_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME unit COMMAND clearway_tests)
