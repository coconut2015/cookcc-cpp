cmake_minimum_required (VERSION 3.20)

project (calculator LANGUAGES CXX)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)

# cookcc-cpp, installed; -DCMAKE_PREFIX_PATH=<dir> tells where, and -DCOOKCC_JAR=<jar> where CookCC is
find_package (cookcc-cpp REQUIRED)

add_executable (calc main.cpp)

# writes calc_parser.hpp, which calc.hpp includes
cookcc_generate (TARGET calc GRAMMAR calc.hpp OUTPUT calc_parser.hpp)
