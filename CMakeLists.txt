cmake_minimum_required(VERSION 3.16)
project(inferp_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# --- HiGHS (linear programming solver), downloaded and built automatically ---
include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)   # link HiGHS into our programs
set(BUILD_TESTING     OFF CACHE BOOL "" FORCE)   # skip HiGHS's own tests
set(BUILD_EXAMPLES    OFF CACHE BOOL "" FORCE)
set(FAST_BUILD        ON  CACHE BOOL "" FORCE)
set(ZLIB              OFF CACHE BOOL "" FORCE)   # no extra dependency
FetchContent_Declare(
    highs
    GIT_REPOSITORY https://github.com/ERGO-Code/HiGHS.git
    GIT_TAG        v1.11.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(highs)

enable_testing()

# --- The two parts of the algorithm ---
add_library(inferp_logic src/logic.cpp)                 # text -> truth-table rows
target_include_directories(inferp_logic PUBLIC src)

add_library(inferp_lp src/lp.cpp)                       # truth-table rows -> min and max
target_include_directories(inferp_lp PUBLIC src)
target_link_libraries(inferp_lp PUBLIC highs::highs)

# --- The main program: inferP() and the examples ---
add_executable(inferp src/main.cpp)
target_link_libraries(inferp PRIVATE inferp_logic inferp_lp)

# --- Tests (run all with ctest) ---
add_executable(test_logic tests/test_logic.cpp)
target_link_libraries(test_logic PRIVATE inferp_logic)
add_test(NAME test_logic COMMAND test_logic)

add_executable(test_lp tests/test_lp.cpp)
target_link_libraries(test_lp PRIVATE inferp_lp)
add_test(NAME test_lp COMMAND test_lp)

add_test(NAME examples COMMAND inferp)                  # all examples must match R
