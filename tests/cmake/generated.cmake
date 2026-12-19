# Checks that examples/calculator/generated/calc_parser.hpp, which is there for people to read, is
# what the tool writes.
#
#   cmake -DTOOL=<cookcc-cpp> -DJAR=<jar> -DEXAMPLE=<examples/calculator> -DWORK=<dir>
#         [-DUPDATE=ON] -P generated.cmake
#
# UPDATE=ON writes the file instead.

file (REMOVE_RECURSE "${WORK}")
file (MAKE_DIRECTORY "${WORK}")
file (COPY "${EXAMPLE}/calc.hpp" DESTINATION "${WORK}")
execute_process (
    COMMAND "${TOOL}" -o calc_parser.hpp --cookcc-jar "${JAR}" calc.hpp
    WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err)
if (NOT exit_code EQUAL 0)
    message (FATAL_ERROR "cookcc-cpp failed (${exit_code}):\n${out}${err}")
endif ()
if (UPDATE)
    file (COPY "${WORK}/calc_parser.hpp" DESTINATION "${EXAMPLE}/generated")
    return ()
endif ()
# a checkout on Windows can have other line ends
execute_process (
    COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol
            "${WORK}/calc_parser.hpp" "${EXAMPLE}/generated/calc_parser.hpp"
    RESULT_VARIABLE different)
if (different)
    message (FATAL_ERROR "${EXAMPLE}/generated/calc_parser.hpp is not what cookcc-cpp writes. "
                         "Run this script with -DUPDATE=ON, and commit the file.")
endif ()
