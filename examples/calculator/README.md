# Calculator

A complete project to copy: `calc.hpp` is the grammar, `main.cpp` runs it, and `cookcc_generate ()` in
`CMakeLists.txt` generates the parser.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=<where cookcc-cpp is installed> -DCOOKCC_JAR=<cookcc.jar>
cmake --build build
printf '1 + 2 * 3\n' | build/calc
```

The generated header is [calc_parser.hpp](calc_parser.hpp), next to the grammar, as the `output` option
in `calc.hpp` says. The build writes it again when the grammar changes.
