#include <map>
#include <set>

#include "check.h"
#include "gen/gen.h"
#include "track/track.h"

using namespace cw;

namespace {

std::vector<Truth> truth_seq() {
  GenParams g;
  g.profile = *find_profile("small");
  std::vector<Truth> t;
  for (int r = 0; r < kRevisions; ++r) t.push_back(gen_truth(g, r));
  return t;
}

// What a correct tracker would print, built straight from the truth.
std::vector<TrackedRevision> perfect(const std::vector<Truth>& t, const std::vector<StatusAction>& actions) {
  auto st = expected_statuses(t, actions);
  std::map<uint64_t, std::string> id;
  std::set<uint64_t> prev;
  std::vector<TrackedRevision> out(t.size());
  for (size_t r = 0; r < t.size(); ++r) {
    std::set<uint64_t> live;
    for (size_t i = 0; i < t[r].clashes.size(); ++i) {
      const auto& c = t[r].clashes[i];
      if (!id.count(c.key)) id[c.key] = "C-" + std::to_string(id.size() + 1);
      out[r].live.push_back({id[c.key], c.a, c.b, c.kind, st[r][i]});
      live.insert(c.key);
    }
    for (uint64_t k : prev) {
      if (!live.count(k)) out[r].resolved.push_back(id[k]);
    }
    prev = live;
  }
  return out;
}

}  // namespace

TEST(tracking_checker_accepts_a_correct_tracker) {
  auto t = truth_seq();
  auto actions = gen_status_actions(t);
  CHECK(!actions.empty());
  auto tc = check_tracking(t, actions, perfect(t, actions));
  CHECK(tc.pass);
  for (const auto& p : tc.problems) std::printf("    %s\n", p.c_str());
}

TEST(tracking_checker_catches_changed_id) {
  auto t = truth_seq();
  auto actions = gen_status_actions(t);
  auto out = perfect(t, actions);
  REQUIRE(!out[5].live.empty());
  out[5].live[0].id = "C-999999";
  CHECK(!check_tracking(t, actions, out).pass);
}

TEST(tracking_checker_catches_lost_status) {
  auto t = truth_seq();
  auto actions = gen_status_actions(t);
  auto out = perfect(t, actions);
  bool changed = false;
  for (auto& rev : out) {
    for (auto& c : rev.live) {
      if (!changed && (c.status == "assigned" || c.status == "approved")) {
        c.status = "active";
        changed = true;
      }
    }
  }
  REQUIRE(changed);
  CHECK(!check_tracking(t, actions, out).pass);
}

TEST(tracking_checker_catches_missing_resolved_and_reuse) {
  auto t = truth_seq();
  auto actions = gen_status_actions(t);
  auto out = perfect(t, actions);
  size_t r = 1;
  while (r < out.size() && out[r].resolved.empty()) ++r;
  REQUIRE(r < out.size());
  auto broken = out;
  broken[r].resolved.pop_back();
  CHECK(!check_tracking(t, actions, broken).pass);
  // Giving a new clash the id of a resolved one is also wrong.
  broken = out;
  for (size_t k = r; k < broken.size(); ++k) {
    for (auto& c : broken[k].live) {
      if (c.status == "new" && k > r) {
        c.id = out[r].resolved[0];
        k = broken.size();
        break;
      }
    }
  }
  CHECK(!check_tracking(t, actions, broken).pass);
}

TEST(replaced_elements_keep_their_clash) {
  // At least one clash changes its element pair between revisions while
  // keeping its key: the case that pair-matching trackers get wrong.
  auto t = truth_seq();
  std::map<uint64_t, std::set<std::pair<Guid, Guid>>> pairs;
  for (const auto& rev : t) {
    for (const auto& c : rev.clashes) pairs[c.key].insert({c.a, c.b});
  }
  int changed = 0;
  for (const auto& [k, s] : pairs) changed += s.size() > 1;
  CHECK(changed > 0);
}
