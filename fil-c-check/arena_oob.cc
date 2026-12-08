// One-byte out-of-bounds read INSIDE a pmr arena block: invisible to ASan
// (no redzone inside the arena), should trap under Fil-C.
#include <cstdio>
#include <memory_resource>
#include <string>
int main() {
  std::pmr::monotonic_buffer_resource arena(4096);
  std::pmr::string s{"hello", &arena};
  const char* p = s.data();
  char c = p[s.size()];  // reads the byte just past the string, still in-arena
  std::printf("read %d\n", (int)c);
  return 0;
}
