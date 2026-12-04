#include <cstring>
#include <exception>

#include "check.h"

namespace cwtest {

std::vector<Case>& registry() {
  static std::vector<Case> r;
  return r;
}

static int g_failures = 0;

void fail(const char* file, int line, const std::string& what) {
  ++g_failures;
  std::printf("  FAIL %s:%d: %s\n", file, line, what.c_str());
}

}  // namespace cwtest

int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : nullptr;
  int ran = 0, failed_tests = 0;
  for (const auto& c : cwtest::registry()) {
    if (only && std::strstr(c.name, only) == nullptr) continue;
    int before = cwtest::g_failures;
    try {
      c.fn();
    } catch (const cwtest::Stop&) {
    } catch (const std::exception& e) {
      cwtest::fail(c.name, 0, std::string("unexpected exception: ") + e.what());
    }
    ++ran;
    bool ok = cwtest::g_failures == before;
    if (!ok) ++failed_tests;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", c.name);
  }
  std::printf("%d tests, %d failed\n", ran, failed_tests);
  return failed_tests == 0 ? 0 : 1;
}
