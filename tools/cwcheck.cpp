// cwcheck: run the production engine on a generated model and grade it.
#include <chrono>
#include <cstdio>

#include "cli.h"
#include "common/notimpl.h"
#include "engine/engine.h"
#include "score/score.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  int rev = cli::revision(argc, argv);
  Truth truth;
  Model m = gen_model(g, rev, &truth);
  try {
    auto t0 = std::chrono::steady_clock::now();
    auto clashes = engine_check(m, default_rules(), {});
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::string out = cli::arg(argc, argv, "--out");
    if (!out.empty()) write_report_csv(out, clashes);
    auto r = score_report(truth, clashes);
    std::printf("engine %s rev %d: %zu clashes in %.2f s\n  %s\n", g.profile.name.c_str(), rev, clashes.size(), secs,
                summarize(r).c_str());
    return r.pass ? 0 : 1;
  } catch (const NotImplemented& e) {
    std::printf("BLOCKED %s\n", e.what());
    return 3;
  }
}
