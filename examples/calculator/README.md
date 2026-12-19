# Calculator

A complete project to copy: `calc.hpp` is the grammar, `main.cpp` runs it, and `cookcc_generate ()` in
`CMakeLists.txt` generates the parser in the build directory.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=<where cookcc-cpp is installed> -DCOOKCC_JAR=<cookcc.jar>
cmake --build build
printf '1 + 2 * 3\n' | build/calc
```

[generated/calc_parser.hpp](generated/calc_parser.hpp) is a copy of the generated header, to show what
it looks like. The build does not use it.
