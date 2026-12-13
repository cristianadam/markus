Single header markdown file implemented in markus.h using C++20 with no 
external dependencies, implemented in GoogleStyle, adhering to CommonMark spec
plus opt-in GFM extensions (table, autolink, strikethrough, tasklist, tagfilter) and an opt-in LaTeX math extension (mirroring md4c's MD_FLAG_LATEXMATHSPANS; inline `$...$` and display `$$...$$` spans with verbatim content),
streaming APIs (`StreamingMarkdownParser` emitting HTML, `StreamingBlockParser`
delivering top-level blocks as AST ranges) for progressive rendering of
incrementally-arriving Markdown,
parsing GitHub-style line-leading `<details>` sections into a structured
`DetailsBlock`,
and tested via `run_tests.sh` to run all tests or by the following that takes
in one or more specific test numbers that can be run.

`run_tests.sh [TEST_NUMBER] ...`

The file `main.cc` runs the markus.h library. The main executable to test input 
Markdown (via stdin) and output HTML (via stdout) is built via CMake.

## Build system: CMake

Configure and build:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
```

Run all 655 CommonMark spec tests:
```bash
ctest --test-dir build
```

Run specific test numbers (e.g. tests 1, 2, 3):
```bash
ctest --test-dir build -R "Example_(1|2|3)$"
```

Run the benchmark (compares markus vs cmark-gfm vs md4c; cmark-gfm runs in plain CommonMark mode):
```bash
./run_bench.sh [--iterations N] [SAMPLES_DIR]
# or via CMake target:
cmake --build build --target run_bench
```

Code coverage (gcov/llvm-cov; report via gcovr, filtered to markus.h):
```bash
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON \
      -DMARKUS_BUILD_GFM_TESTS=ON -DMARKUS_ENABLE_COVERAGE=ON
cmake --build build-cov && ctest --test-dir build-cov
gcovr build-cov --filter 'markus\.h' --html-details coverage.html --print-summary
```
CI runs the same flow in the `coverage` job of `.github/workflows/ci.yml`,
uploads the HTML/XML report as an artifact, and pushes `coverage.xml` to
Codecov (badge in README.md; needs `CODECOV_TOKEN` secret only for private repos).

Opt-in GFM feature tests (run cmark-gfm's GFM spec extension sections against
markus). Markus implements the GFM extensions (table, autolink, strikethrough,
tasklist, tagfilter); these tests exercise them against cmark-gfm's reference
output and are excluded from the default CommonMark run:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DMARKUS_BUILD_GFM_TESTS=ON
cmake --build build --target test_gfm
ctest --test-dir build -R 'markus\.gfm\.' --output-on-failure
```

Build types: `Release` (default), `Debug`, `Profile` (adds `-pg` for gprof).

To build without tests (faster, e.g. for CI release builds):
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build
```

## Safe C++ (memory-safety proof)

`markus.h` and `main.cc` are written to be Safe-C++-legal (no raw pointers,
pointer arithmetic, `new`/`delete`, `__unsafe`, etc.). Verify with:

```bash
./safe-c-check.sh
```

The script finds `safec++` via `$SAFECXX`, `PATH`, or the local toolchain
(`/Users/cristian/Tools/safe-c-macos-arm64/bin/safec++`) and runs
`safec++ -fsafe-cxx -fsyntax-only` over `safe-c-check/check.cc` (a TU
exercising `markus.h`) and `main.cc`; it skips with a message if no toolchain
is present. CI runs the same check in the `safe-c` job of
`.github/workflows/ci.yml` (Safe C release package in a container), and
`safe-c-check/Dockerfile` reproduces it locally via Docker.

Design notes for Safe C++ compliance: AST nodes own their strings
(`std::string`, no views into a shared arena); `InlineParser` is a
`[[gsl::Pointer]]` view class constructed per text over an owning
`InlineState`; `Result<T>` is `std::optional<T>`; no `std::pmr` (not on the
Safe C++ allowed-library list).

## Fuzzing

`fuzz/` holds the fuzzing harness (modeled on cmark-gfm's `fuzz/`): a single
`fuzz_markus.cc` drives a quadratic amplifier (config prefix + repeated segment)
through both the batch path (`Parse`/`RenderHtml`/`DebugAst`) and the
`StreamingMarkdownParser`. Two targets can be built (see `-DMARKUS_BUILD_FUZZER`):

- `fuzz_markus_standalone` — standalone / AFL++ driver, built with any compiler
  (`-DMARKUS_BUILD_FUZZER=ON`). Replays a file or directory:
  `./build/fuzz_markus_standalone fuzz/corpus`. This is the recommended local
  path — run it under AFL++ with `./fuzz/run_fuzz.sh afl` (dumb mode, or build
  the target with `afl-clang-fast` for edge-guided fuzzing).
- `fuzz_markus` — libFuzzer harness, best in CI/Linux where the per-unit
  `-timeout` works. Configure the whole tree with a fuzzer-capable compiler
  (the default Apple clang lacks the libFuzzer runtime):
  ```bash
  cmake -S . -B build-fuzz -DBUILD_TESTING=OFF \
        -DCMAKE_CXX_COMPILER=/path/to/fuzzer-capable/clang++ \
        -DMARKUS_BUILD_FUZZER=ON -DMARKUS_BUILD_FUZZER_LIBFUZZER=ON
  cmake --build build-fuzz --target fuzz_markus
  BUILDDIR=build-fuzz ./fuzz/run_fuzz.sh libfuzzer
  ```

`fuzz/corpus/` are the seed inputs and `fuzz/fuzzing_dictionary` is the libFuzzer
dictionary. `fuzz/run_fuzz.sh` wraps the build-and-run commands
(`replay` | `libfuzzer` | `afl`).

## Key files
- `markus.h` — single-header C++20 Markdown-to-HTML library (lookup tables, inline optimizations; includes `StreamingMarkdownParser` (HTML) and `StreamingBlockParser` (AST) for incremental/progressive rendering, and `DetailsBlock` for GitHub `<details>` sections)
- `main.cc` — CLI entry point: reads Markdown from stdin, outputs HTML to stdout (`--ast` flag for AST debug output; `-e <ext>` enables a GFM extension: table, autolink, strikethrough, tasklist, tagfilter, latexmath; `--unsafe` accepts raw HTML (the default); `--safe` enables `Options::safe`, cmark-style omission of raw HTML and `javascript:`/`vbscript:`/`file:`/non-image `data:` URLs; `--stream` emits HTML as blocks complete, reading stdin in chunks)
- `bench.cc` — benchmark comparing markus vs cmark-gfm vs md4c performance (plain CommonMark suite plus per-extension GFM benchmarks and a LaTeX math benchmark; md4c runs with MD_FLAG_LATEXMATHSPANS for the math benchmark, cmark-gfm has no math extension so it runs plain)
- `tests/test_markus.cc` — gtest-based test suite wrapping the CommonMark spec_tests.py (655 examples, spec from the `commonmark-spec` submodule) plus test suites for `StreamingMarkdownParser`, `StreamingBlockParser`, `DetailsBlock`, and `CodeBlock::fence_char`
- `tests/test_gfm.cc` — opt-in GFM feature tests (cmark-gfm GFM spec vs markus; `-DMARKUS_BUILD_GFM_TESTS=ON`)
- `fuzz/fuzz_markus.cc` — fuzzing harness (quadratic amplifier; exercises batch + streaming paths); builds as the libFuzzer target `fuzz_markus` and as the standalone/AFL driver `fuzz_markus_standalone`

Submodules: `commonmark-spec` (cmark) supplies the CommonMark spec for the compliance suite;
`cmark-gfm` supplies the benchmark library and the GFM spec for feature tests; `md4c` is a
benchmark comparison target.
- `CMakeLists.txt` — top-level CMake build configuration
- `run_tests.sh` — wrapper that builds and runs ctest (supports specific test numbers)
- `run_bench.sh` — wrapper that builds and runs the benchmark binary
- `safe-c-check.sh` — runs `safec++ -fsafe-cxx -fsyntax-only` over `markus.h` (via `safe-c-check/check.cc`) and `main.cc`; skips with a message if the Safe C++ toolchain is not found
