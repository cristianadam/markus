// Read past the END of the arena block itself (the arena is 16 bytes; the
// string needs more, so pmr allocates a bigger block -- read way past any
// allocation).
#include <cstdio>
#include <memory_resource>
#include <string>
int main() {
  std::pmr::monotonic_buffer_resource arena(16);
  std::pmr::string s{"hello world, this is definitely more than 16 bytes", &arena};
  const char* p = s.data();
  // Read 64 bytes past the end of the string object's buffer.
  volatile char acc = 0;
  for (int i = 0; i < 64; i++) acc += p[s.size() + i];
  std::printf("acc %d size %zu\n", (int)acc, s.size());
  return 0;
}
