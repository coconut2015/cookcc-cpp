# A library whose grammar needs the target's include directories, macros and C++ standard, with
# the generated header in a directory of its own and the warning flag on one source only. Some of
# them are only for C++, and some are set after the call.
cmake_minimum_required (VERSION 3.20)

project (library LANGUAGES CXX)

find_package (cookcc-cpp REQUIRED)

add_library (words STATIC src/words.cpp)
target_include_directories (words PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/include>"
                            PRIVATE src)
target_compile_definitions (words PRIVATE WORDS_INTERNAL "WORDS_NAME=\"a name\""
                            $<$<COMPILE_LANGUAGE:CXX>:WORDS_CXX=1>)
cookcc_generate (TARGET words GRAMMAR src/words.hpp OUTPUT gen/words/words_lexer.hpp
                 SOURCES src/words.cpp DEPENDS include/count.hpp LEXER_TABLE compressed)
# the source includes it as <words/words_lexer.hpp>
target_include_directories (words PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gen")
set_target_properties (words PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON)
target_compile_definitions (words PRIVATE WORDS_LATE)

add_executable (app app.cpp)
target_link_libraries (app PRIVATE words)
target_compile_features (app PRIVATE cxx_std_17)
