// Grades a clash report against the generator's ground truth for one
// revision. Pass means: every planted clash found with the right kind, and
// fewer than 1% of reported clashes are false (docs/SPEC.md §6).
#pragma once
#include <string>
#include <vector>

#include "gen/gen.h"
#include "model/clash.h"

namespace cw {

struct ScoreResult {
  size_t truth = 0, reported = 0, found = 0, missed = 0, wrong_kind = 0, false_clashes = 0, near_reported = 0;
  double false_rate = 0;
  bool pass = false;
  std::vector<std::string> examples;  // a few readable problems
};

ScoreResult score_report(const Truth& truth, const std::vector<Clash>& report);
std::string summarize(const ScoreResult& r);

// Report files: CSV with header "guid_a,guid_b,kind,value".
void write_report_csv(const std::string& path, const std::vector<Clash>& report);
std::vector<Clash> read_report_csv(const std::string& path);

// Truth files: CSV with header "key,guid_a,guid_b,kind,plant".
void write_truth_csv(const std::string& path, const Truth& t);

}  // namespace cw
