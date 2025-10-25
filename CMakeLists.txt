cmake_minimum_required(VERSION 3.10)
project(BitTest C)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Include directories
include_directories(include)

# Add executable
add_executable(bit_test src/main.c src/bitvec.c src/relation.c src/partition.c src/algorithms.c)

# Test executables
add_executable(test_agreeing_to_disagree src/test_agreeing_to_disagree.c src/bitvec.c src/relation.c src/partition.c src/algorithms.c)

# Optional: Set output directory
set_target_properties(bit_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
set_target_properties(test_agreeing_to_disagree PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

