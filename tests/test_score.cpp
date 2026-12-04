#include <cstdio>

#include "check.h"
#include "gen/gen.h"
#include "score/score.h"

using namespace cw;

namespace {
Truth sample_truth() {
  GenParams g;
  g.profile = *find_profile("medium");
  return gen_truth(g, 0);
}
std::vector<Clash> perfect(const Truth& t) {
  std::vector<Clash> out;
  for (const auto& c : t.clashes) out.push_back({c.a, c.b, c.kind, 1.0});
  return out;
}
}  // namespace

TEST(score_perfect_report_passes) {
  Truth t = sample_truth();
  REQUIRE(t.clashes.size() > 50);
  auto r = score_report(t, perfect(t));
  CHECK(r.pass);
  CHECK(r.found == t.clashes.size());
}

TEST(score_one_miss_fails) {
  Truth t = sample_truth();
  auto rep = perfect(t);
  rep.pop_back();
  auto r = score_report(t, rep);
  CHECK(!r.pass);
  CHECK(r.missed == 1);
}

TEST(score_wrong_kind_fails) {
  Truth t = sample_truth();
  auto rep = perfect(t);
  rep[0].kind = rep[0].kind == ClashKind::Hard ? ClashKind::Clearance : ClashKind::Hard;
  CHECK(!score_report(t, rep).pass);
}

TEST(score_false_rate_threshold) {
  Truth t = sample_truth();
  auto rep = perfect(t);
  rep.push_back({{9, 9}, {9, 10}, ClashKind::Hard, 5.0});
  auto r = score_report(t, rep);
  CHECK(r.false_clashes == 1);
  CHECK(r.pass == (r.false_rate < 0.01));
  // Enough false clashes to cross 1% always fails.
  for (uint64_t i = 0; i < rep.size() / 50 + 2; ++i) rep.push_back({{7, i}, {8, i}, ClashKind::Hard, 5.0});
  CHECK(!score_report(t, rep).pass);
}

TEST(score_duplicates_count_as_false) {
  Truth t = sample_truth();
  auto rep = perfect(t);
  rep.push_back(rep[0]);
  CHECK(score_report(t, rep).false_clashes == 1);
}

TEST(report_csv_round_trip) {
  Truth t = sample_truth();
  auto rep = perfect(t);
  std::string path = "clearway-test-report.csv";
  write_report_csv(path, rep);
  auto back = read_report_csv(path);
  std::remove(path.c_str());
  REQUIRE(back.size() == rep.size());
  CHECK(score_report(t, back).pass);
}
