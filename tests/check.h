// Tiny test helper: TEST(name) { CHECK(...); }  Run with a name part as argument to filter.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

struct Test { const char* name; void (*run)(); };
inline std::vector<Test>& tests() { static std::vector<Test> all; return all; }
struct Register { Register(const char* name, void (*run)()) { tests().push_back({name, run}); } };

#define TEST(name) \
  static void name(); \
  static Register register_##name(#name, name); \
  static void name()
#define CHECK(c) \
  do { if (!(c)) { printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)

int main(int argc, char** argv) {
  int count = 0;
  for (const Test& t : tests()) {
    if (argc > 1 && !strstr(t.name, argv[1])) continue;
    t.run();
    printf("ok  %s\n", t.name);
    count++;
  }
  printf("%d tests passed\n", count);
}
