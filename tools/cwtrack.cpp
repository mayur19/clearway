// cwtrack: run the tracker over all ten revisions of a profile and check
// ids, statuses and resolved lists against the ground truth.
#include <cstdio>

#include "cli.h"
#include "common/notimpl.h"
#include "engine/engine.h"
#include "track/track.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  std::vector<Truth> truth;
  for (int r = 0; r < kRevisions; ++r) truth.push_back(gen_truth(g, r));
  auto actions = gen_status_actions(truth);
  try {
    Tracker tracker;
    std::vector<TrackedRevision> out;
    for (int r = 0; r < kRevisions; ++r) {
      Model m = gen_model(g, r, nullptr);
      auto clashes = engine_check(m, default_rules(), {});
      std::vector<StatusAction> mine;
      for (const auto& a : actions) {
        if (a.rev == r) mine.push_back(a);
      }
      out.push_back(tracker.next(clashes, m, mine));
    }
    auto tc = check_tracking(truth, actions, out);
    std::printf("%s %zu checks, %zu failures\n", tc.pass ? "PASS" : "FAIL", tc.checks, tc.failures);
    for (const auto& p : tc.problems) std::printf("  %s\n", p.c_str());
    return tc.pass ? 0 : 1;
  } catch (const NotImplemented& e) {
    std::printf("BLOCKED %s\n", e.what());
    return 3;
  }
}
