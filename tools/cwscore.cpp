// cwscore: grade any clash report CSV against the ground truth.
//   cwscore --profile small --rev 3 --report report.csv
#include <cstdio>

#include "cli.h"
#include "score/score.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  int rev = cli::revision(argc, argv);
  std::string path = cli::arg(argc, argv, "--report");
  if (path.empty()) {
    std::fprintf(stderr, "usage: cwscore --profile P --rev R --report report.csv\n");
    return 2;
  }
  auto r = score_report(gen_truth(g, rev), read_report_csv(path));
  std::printf("%s\n", summarize(r).c_str());
  for (const auto& e : r.examples) std::printf("  %s\n", e.c_str());
  return r.pass ? 0 : 1;
}
