cmake_minimum_required(VERSION 3.16)
project(MiniBacktester)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler flags for optimization
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/Engine.cpp
    src/OrderBook.cpp
    src/Strategy.cpp
    src/SMA.cpp
    src/VWAP.cpp
    src/CSVReader.cpp
    src/PerformanceMetrics.cpp
)

# Main executable
add_executable(backtester src/main.cpp ${SOURCES})

# Test executable
add_executable(tests tests/backtester_tests.cpp ${SOURCES})

# Link libraries (if needed)
# target_link_libraries(backtester pthread)