// Included before everything else in the program of each lexer.
#pragma once

// Code that differs for each rule, so that the compiler cannot merge it with that of another rule.
#if defined(_MSC_VER) && !defined(__clang__)
// MSVC has no inline assembly for x64, so this is a single store. MSVC 19.52 keeps one for each rule
// in the lexers of all generators.
inline volatile int benchmarkWork;
#define WORK(n) (benchmarkWork = (n))
#else
// it has no instructions
#define WORK(n) __asm__ volatile ("/* rule " #n " */")
#endif
