#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>

#include "check.h"

namespace fs = std::filesystem;

TEST(every_task_id_in_the_code_exists_in_tasks_md) {
  const fs::path root = CLEARWAY_SOURCE_DIR;
  std::ifstream tf(root / "docs" / "TASKS.md");
  REQUIRE(tf.good());
  std::stringstream ts;
  ts << tf.rdbuf();
  const std::string tasks = ts.str();
  const std::regex id_re("CW-[0-9]{3,4}");
  std::set<std::string> defined;
  const std::regex row_re("\\| (CW-[0-9]{3,4}) \\|");
  for (std::sregex_iterator it(tasks.begin(), tasks.end(), row_re), end; it != end; ++it) {
    defined.insert((*it)[1]);
  }
  CHECK(defined.size() >= 150);
  size_t referenced = 0;
  for (const char* dir : {"src", "tools", "tests", "web/src", "bench"}) {
    if (!fs::exists(root / dir)) continue;
    for (const auto& entry : fs::recursive_directory_iterator(root / dir)) {
      if (!entry.is_regular_file()) continue;
      std::ifstream f(entry.path());
      std::stringstream ss;
      ss << f.rdbuf();
      const std::string text = ss.str();
      for (std::sregex_iterator it(text.begin(), text.end(), id_re), end; it != end; ++it) {
        ++referenced;
        if (!defined.count(it->str())) {
          cwtest::fail(entry.path().c_str(), 0, it->str() + " is not defined in docs/TASKS.md");
        }
      }
    }
  }
  CHECK(referenced > 0);
}
