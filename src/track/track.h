// Clash tracking across model revisions (docs/SPEC.md §7). Each clash gets
// an id when first seen and must keep it for as long as it lives, even when
// one of its elements is deleted and re-created under a new GUID. Review
// statuses set by people carry forward from revision to revision.
#pragma once
#include <string>
#include <vector>

#include "gen/gen.h"
#include "model/clash.h"

namespace cw {

// A review decision made while looking at revision `rev`, addressed by the
// clash's element pair in that revision.
struct StatusAction {
  int rev;
  Guid a, b;
  std::string status;  // "assigned" or "approved"
};

struct TrackedClash {
  std::string id;
  Guid a, b;
  ClashKind kind = ClashKind::Hard;
  std::string status;  // new | active | assigned | approved
};

struct TrackedRevision {
  std::vector<TrackedClash> live;
  std::vector<std::string> resolved;  // ids live in the previous revision and gone now
};

// Deterministic review decisions for a ten-revision truth sequence.
std::vector<StatusAction> gen_status_actions(const std::vector<Truth>& per_rev);

// The status each truth clash must show in each revision: index [rev][i]
// matches per_rev[rev].clashes[i].
std::vector<std::vector<std::string>> expected_statuses(const std::vector<Truth>& per_rev,
                                                        const std::vector<StatusAction>& actions);

struct TrackCheck {
  size_t checks = 0, failures = 0;
  std::vector<std::string> problems;  // first few failures, readable
  bool pass = false;
};

TrackCheck check_tracking(const std::vector<Truth>& per_rev, const std::vector<StatusAction>& actions,
                          const std::vector<TrackedRevision>& out);

// The tracker itself: matches this revision's clashes to the previous
// revision's. Not built yet.
class Tracker {
 public:
  TrackedRevision next(const std::vector<Clash>& clashes, const Model& model, const std::vector<StatusAction>& actions);
};

}  // namespace cw
