// cwref: run the slow reference checker on a generated model and grade it
// against the ground truth. Single-threaded and memory-hungry; the full
// profile needs --allow-full.
#include <chrono>
#include <cstdio>

#include "cli.h"
#include "ref/reference.h"
#include "score/score.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  int rev = cli::revision(argc, argv);
  if (g.profile.name == "full" && !cli::flag(argc, argv, "--allow-full")) {
    std::fprintf(stderr, "the reference checker is meant for dev, small and medium; pass --allow-full to run it anyway\n");
    return 2;
  }
  Truth truth;
  Model m = gen_model(g, rev, &truth);
  auto t0 = std::chrono::steady_clock::now();
  auto clashes = reference_check(m, default_rules());
  double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  std::string out = cli::arg(argc, argv, "--out");
  if (!out.empty()) write_report_csv(out, clashes);
  auto r = score_report(truth, clashes);
  std::printf("reference %s rev %d: %zu elements, %zu clashes in %.2f s\n  %s\n", g.profile.name.c_str(), rev,
              m.elements.size(), clashes.size(), secs, summarize(r).c_str());
  return r.pass ? 0 : 1;
}
