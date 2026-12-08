#!/bin/bash
# Runs inside the markus-filc image with the markus repo mounted at /src.
# Builds main + test_markus with Fil-C's clang++ (everything linked against
# Fil-C's libc/libc++, so the runtime checks cover the whole program) and runs
# the full CommonMark spec suite under ctest.
set -euo pipefail

# The repo is mounted from the host with a different uid; git refuses to
# operate on it otherwise (FetchContent clones into the build dir).
git config --global --add safe.directory /src
git config --global --add safe.directory '*'

REPO=/src
BUILD=${REPO}/build-filc

echo "== Fil-C version =="
/opt/filc/build/bin/clang++ --version | head -2

echo "== Smoke test: compile and run a tiny Fil-C C++ program =="
cat > /tmp/fil_smoke.cc <<'EOF'
#include <string>
#include <vector>
#include <iostream>
int main() {
  std::vector<std::string> v{"a", "b", "c"};
  std::string s;
  for (const auto& x : v) s += x;
  std::cout << s << std::endl;
  return s == "abc" ? 0 : 1;
}
EOF
/opt/filc/build/bin/clang++ -O1 -std=c++20 -o /tmp/fil_smoke /tmp/fil_smoke.cc
/tmp/fil_smoke

echo "== Configure (Fil-C clang++) =="
# -O2, not -O3: Fil-C's -O3 takes >15 min on test_markus.cc alone (gtest +
# the 9k-line markus.h in one TU). The optimization level does not affect
# Fil-C's runtime memory-safety checks.
cmake -S "${REPO}" -B "${BUILD}" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=ON \
  -DCMAKE_CXX_COMPILER=/opt/filc/build/bin/clang++ \
  -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG"

echo "== Build main + test_markus =="
start=$(date +%s)
cmake --build "${BUILD}" --target main test_markus -j"$(nproc)"
echo "Build took $(( $(date +%s) - start ))s"

echo "== Run CommonMark spec tests under ctest =="
# The test harness spawns build/main per spec example; point it at the
# Fil-C-built binary.
MARKUS_MAIN="${BUILD}/main" \
MARKUS_SPEC="${REPO}/commonmark-spec/test/spec.txt" \
  ctest --test-dir "${BUILD}" -j"$(nproc)" --output-on-failure

echo "== Mutation-fuzz under Fil-C =="
# libFuzzer/AFL instrumentation does not compose with Fil-C's runtime, so the
# standalone harness is driven by a dumb mutation loop; any Fil-C safety panic
# (non-zero exit) fails the run.
/opt/filc/build/bin/clang++ -std=c++20 -O1 -I"${REPO}" -DMARKUS_FUZZ_STANDALONE \
  "${REPO}/fuzz/fuzz_markus.cc" -o "${BUILD}/fuzz_fil"
python3 "${REPO}/fil-c-check/fuzz_fil.py" "${BUILD}/fuzz_fil" "${REPO}/fuzz/corpus" 120
test -z "$(ls -A "${BUILD}/crashes" 2>/dev/null)" || {
  echo "Fil-C fuzzing found crashes:"; ls -la "${BUILD}/crashes"; exit 1; }
