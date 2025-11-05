cmake_minimum_required(VERSION 3.5)

# ALL OF THE SPECIFIED NAMES IN THIS CMAKE ARE REQUIRED.
# Set the project name variable to assignment3.
# THIS IS REQUIRED
project(assignment3)

# CMAKE_C_FLAGS AND CMAKE_CXX_FLAGS here
set(CMAKE_C_FLAGS "-std=c11 -Wall -Wextra -Wshadow -Wno-sign-compare")
set(CMAKE_CXX_FLAGS "-std=c++11 -Wall -Wextra -Wshadow -Wno-sign-compare" )

# Specific paths for Hellbender
set(CS4520_INCLUDE_DIRS "/cluster/pixstor/class/cs4520/include")
set(CS4520_LIB_DIRS "/cluster/pixstor/class/cs4520/lib")
include_directories(${CS4520_INCLUDE_DIRS})
link_directories(${CS4520_LIB_DIRS})

# Add our include directory to CMake's search paths.
# THIS IS REQUIRED
include_directories(include)

# Create library from dyn_array so we can use it later.
add_library(dyn_array SHARED src/dyn_array.c)
add_library(process_scheduling SHARED src/process_scheduling.c)
add_library(test SHARED test/tests.cpp)

# Compile the analysis executable.
add_executable(analysis src/analysis.c)

# Compile the the tester executable.
add_executable(${PROJECT_NAME}_test test/tests_main.cpp)

# link the dyn_array library we compiled against our analysis executable.
target_link_libraries(analysis dyn_array process_scheduling)

# Link ${PROJECT_NAME}_test with dyn_array and gtest and pthread libraries
target_link_libraries(${PROJECT_NAME}_test test gtest pthread dyn_array process_scheduling)
