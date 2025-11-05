cmake_minimum_required(VERSION 3.5)

# ALL OF THE SPECIFIED NAMES IN THIS CMAKE ARE REQUIRED.
# Set the project name variable to assignment3.
# THIS IS REQUIRED
project(threadpics)

# CMAKE_C_FLAGS AND CMAKE_CXX_FLAGS here
set(CMAKE_C_FLAGS "-Wall -Werror -g -fPIC")
set(CMAKE_CXX_FLAGS "-Wall -Werror -g -fPIC" )

# Specific paths for Hellbender
set(CS4520_INCLUDE_DIRS "/cluster/pixstor/class/cs4520/include")
set(CS4520_LIB_DIRS "/cluster/pixstor/class/cs4520/lib")
include_directories(${CS4520_INCLUDE_DIRS})
link_directories(${CS4520_LIB_DIRS})

# Add our local include directory to CMake's search paths.
include_directories(include)

# Add our local library directory to CMake's search paths.
link_directories(lib)

# Compile the executable.
add_executable(threadpics src/threadpics.c src/student.c)

# link the dyn_array library we compiled against our analysis executable.
target_link_libraries(threadpics jimrfile jimrpics pthread)
