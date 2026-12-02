# inferp-cpp

A C++ implementation of the algorithm behind `inferP()` from the ADA511 course
([original R code](reference/inferP.R)).

Given some known probabilities of logical sentences, `inferP()` finds the
minimum and maximum possible value of a target probability, or reports that the
data contradict each other (`NA` in R). It does this by turning the problem into
two linear programs, solved with [HiGHS](https://highs.dev).

## How it works

1. **Logic** (`src/logic.cpp`): reads the sentences, finds the atoms and builds
   the truth table. Row `k` has atom `i` true if bit `i` of `k` is 1. Each
   probability `P(X | Z)` becomes two lists of 0s and 1s: the rows where `X`
   and `Z` are true (`xz`) and the rows where `Z` is true (`z`).
2. **Linear program** (`src/lp.cpp`): each truth-table row gets an unknown
   probability. Every constraint becomes a linear equation or inequality in
   these unknowns. A conditional target is handled with the Charnes-Cooper
   trick (an extra variable `t`). The program is solved twice, once for the
   minimum and once for the maximum.

## Notation

| Connective | Symbol | Example |
|---|---|---|
| not | `-` | `-a` |
| and | `*` or `&` | `a * b` |
| or | `+` | `a + b` |
| if-then | `>` | `a > b` |

From strongest to weakest: `-`, `*`, `+`, `>`, `&` (the same order as in R).
Use parentheses when in doubt.

A probability is written as an event and a condition, e.g. `P(a + b | c & I)`
is `inferP("a + b", "c & I", ...)`. An empty condition means "always true".

Each piece of data is `{event, condition, relation, value}` with relation
`'='`, `'<'` (at most) or `'>'` (at least), for example
`{"a", "I", '=', 0.3}` for `P(a | I) = 0.3`. Adding a fifth entry compares two
probabilities with the same condition: `{"a", "I", '=', 2, "b"}` means
`P(a | I) = 2 * P(b | I)`.

## Project structure

```
src/inferp.hpp          shared structs and functions (the contract between the two parts)
src/logic.cpp           sentences -> truth-table rows
src/lp.cpp              truth-table rows -> min and max (HiGHS)
src/main.cpp            inferP() and the examples, compared with the R results
tests/test_logic.cpp    tests for the logic part
tests/test_lp.cpp       tests for the LP part, with hand-written rows
reference/              the original R code, and expected.csv with its results
```

## Building and testing

You need CMake (3.16 or newer), a C++17 compiler and Git. HiGHS is downloaded
and built automatically the first time, which takes a few minutes.

**Linux / macOS**

```
cmake -S . -B build
cmake --build build
cd build && ctest --output-on-failure
./inferp
```

**Windows** (Visual Studio Build Tools with "Desktop development with C++")

```
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
cd build
ctest -C Release --output-on-failure
.\Release\inferp.exe
```

`ctest` runs three tests: `test_logic`, `test_lp` and `examples` (every example
in `main.cpp` must give the same result as R).

## Expected results from R

`reference/expected.csv` holds the results of the original R `inferP()` for all
examples. To regenerate it (needs R with the `lpSolve` package):

```
Rscript reference/generate_expected.R
```
