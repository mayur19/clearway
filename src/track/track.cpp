#include "track/track.h"

#include <algorithm>
#include <map>
#include <set>
#include <utility>

#include "common/hash.h"
#include "common/notimpl.h"

namespace cw {

namespace {
using Pair = std::pair<Guid, Guid>;
Pair pair_of(Guid a, Guid b) {
  order_pair(a, b);
  return {a, b};
}
}  // namespace

std::vector<StatusAction> gen_status_actions(const std::vector<Truth>& per_rev) {
  std::vector<StatusAction> out;
  std::map<uint64_t, int> first_seen;
  for (int r = 0; r < static_cast<int>(per_rev.size()); ++r) {
    for (const auto& c : per_rev[r].clashes) {
      bool first = !first_seen.count(c.key);
      if (first) first_seen[c.key] = r;
      uint64_t h = mixn(c.key, 0x535441545553ull, r);
      if (first && h % 3 == 0) out.push_back({r, c.a, c.b, "assigned"});
      else if (!first && h % 5 == 0) out.push_back({r, c.a, c.b, "approved"});
    }
  }
  return out;
}

std::vector<std::vector<std::string>> expected_statuses(const std::vector<Truth>& per_rev,
                                                        const std::vector<StatusAction>& actions) {
  std::map<std::pair<int, Pair>, std::string> act;
  for (const auto& a : actions) act[{a.rev, pair_of(a.a, a.b)}] = a.status;
  std::map<uint64_t, std::string> last;
  std::vector<std::vector<std::string>> out(per_rev.size());
  for (int r = 0; r < static_cast<int>(per_rev.size()); ++r) {
    for (const auto& c : per_rev[r].clashes) {
      auto it = last.find(c.key);
      std::string s = it == last.end() ? "new" : (it->second == "new" ? "active" : it->second);
      auto ai = act.find({r, pair_of(c.a, c.b)});
      if (ai != act.end()) s = ai->second;
      last[c.key] = s;
      out[r].push_back(s);
    }
  }
  return out;
}

TrackCheck check_tracking(const std::vector<Truth>& per_rev, const std::vector<StatusAction>& actions,
                          const std::vector<TrackedRevision>& out) {
  TrackCheck tc;
  auto fail = [&](const std::string& why) {
    ++tc.failures;
    if (tc.problems.size() < 8) tc.problems.push_back(why);
  };
  ++tc.checks;
  if (out.size() != per_rev.size()) {
    fail("expected " + std::to_string(per_rev.size()) + " revisions, got " + std::to_string(out.size()));
    return tc;
  }
  const auto statuses = expected_statuses(per_rev, actions);
  std::map<uint64_t, std::string> id_of;
  std::map<std::string, uint64_t> key_of;
  std::set<uint64_t> prev_live;
  for (size_t r = 0; r < per_rev.size(); ++r) {
    const std::string at = "rev " + std::to_string(r) + ": ";
    std::map<Pair, const TrackedClash*> got;
    for (const auto& t : out[r].live) {
      if (!got.emplace(pair_of(t.a, t.b), &t).second) fail(at + "clash listed twice " + t.id);
    }
    std::set<uint64_t> live;
    for (size_t i = 0; i < per_rev[r].clashes.size(); ++i) {
      const auto& c = per_rev[r].clashes[i];
      live.insert(c.key);
      ++tc.checks;
      auto it = got.find(pair_of(c.a, c.b));
      if (it == got.end()) {
        fail(at + "missing clash " + c.a.hex());
        continue;
      }
      const TrackedClash& t = *it->second;
      got.erase(it);
      if (t.kind != c.kind) fail(at + "wrong kind for " + t.id);
      auto known = id_of.find(c.key);
      if (known == id_of.end()) {
        if (key_of.count(t.id)) fail(at + "id " + t.id + " reused for a different clash");
        id_of[c.key] = t.id;
        key_of[t.id] = c.key;
      } else if (known->second != t.id) {
        fail(at + "id changed from " + known->second + " to " + t.id);
      }
      if (t.status != statuses[r][i]) fail(at + t.id + " status " + t.status + ", want " + statuses[r][i]);
    }
    for (const auto& [p, t] : got) {
      ++tc.checks;
      fail(at + "unexpected clash " + t->id);
    }
    std::set<std::string> want_resolved, got_resolved(out[r].resolved.begin(), out[r].resolved.end());
    for (uint64_t k : prev_live) {
      if (!live.count(k) && id_of.count(k)) want_resolved.insert(id_of[k]);
    }
    ++tc.checks;
    if (want_resolved != got_resolved) {
      fail(at + "resolved list has " + std::to_string(got_resolved.size()) + " ids, want " +
           std::to_string(want_resolved.size()));
    }
    prev_live = std::move(live);
  }
  tc.pass = tc.failures == 0;
  return tc;
}

TrackedRevision Tracker::next(const std::vector<Clash>&, const Model&, const std::vector<StatusAction>&) {
  not_implemented("CW-701", "clash tracking across revisions");
}

}  // namespace cw
