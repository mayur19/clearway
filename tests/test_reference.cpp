#include <map>

#include "check.h"
#include "model/shapes.h"
#include "gen/gen.h"
#include "ref/reference.h"
#include "score/score.h"

using namespace cw;

namespace {
GenParams params(const char* name) {
  GenParams g;
  g.profile = *find_profile(name);
  return g;
}
}  // namespace

TEST(reference_reproduces_dev_truth_in_every_revision) {
  auto g = params("dev");
  for (int rev = 0; rev < kRevisions; ++rev) {
    Truth t;
    Model m = gen_model(g, rev, &t);
    auto r = score_report(t, reference_check(m, default_rules()));
    CHECK(r.pass);
    CHECK(r.false_clashes == 0);
    CHECK(r.found == t.clashes.size());
    CHECK(r.near_reported == 0);
    if (!r.pass) std::printf("    rev %d: %s\n", rev, summarize(r).c_str());
  }
}

TEST(reference_reproduces_small_truth_rev0) {
  auto g = params("small");
  Truth t;
  Model m = gen_model(g, 0, &t);
  auto r = score_report(t, reference_check(m, default_rules()));
  CHECK(r.pass);
  CHECK(r.false_clashes == 0);
  if (!r.pass) std::printf("    %s\n", summarize(r).c_str());
}

TEST(reference_measures_planted_values_exactly) {
  auto g = params("small");
  Truth t;
  Model m = gen_model(g, 0, &t);
  auto clashes = reference_check(m, default_rules());
  std::map<std::pair<Guid, Guid>, double> value;
  for (const auto& c : clashes) value[{c.a, c.b}] = c.value;
  std::map<PlantKind, int> seen;
  for (const auto& c : t.clashes) {
    auto it = value.find({c.a, c.b});
    REQUIRE(it != value.end());
    double v = it->second;
    switch (c.plant) {
      case PlantKind::HardDuctBeam: CHECK_NEAR(v, 150.0, 1e-9); break;
      case PlantKind::HardThin: CHECK_NEAR(v, 2.0, 1e-9); break;
      case PlantKind::ClearPipeTray: CHECK_NEAR(v, 30.0, 1e-9); break;
      case PlantKind::ClearEdge: CHECK_NEAR(v, 49.0, 1e-9); break;
      default: CHECK(v > 1.0 || c.kind == ClashKind::Clearance); break;
    }
    seen[c.plant]++;
  }
  CHECK(seen.size() >= 5);
}

TEST(touching_elements_are_not_clashes) {
  Element a, b;
  a.guid = {1, 1};
  b.guid = {2, 2};
  a.cat = Category::Beam;
  b.cat = Category::Slab;
  a.parts.push_back(make_box({0, 0, 0}, {100, 100, 100}));
  b.parts.push_back(make_box({0, 0, 100}, {100, 100, 200}));
  Clash c;
  CHECK(!reference_pair(a, b, default_rules(), &c));
  b.parts[0] = make_box({0, 0, 99.5}, {100, 100, 200});
  CHECK(!reference_pair(a, b, default_rules(), &c));  // 0.5 mm: inside tolerance
  b.parts[0] = make_box({0, 0, 98.5}, {100, 100, 200});
  CHECK(reference_pair(a, b, default_rules(), &c));
  CHECK(c.kind == ClashKind::Hard);
}

TEST(clearance_needs_different_systems) {
  Element p, q;
  p.guid = {1, 1};
  q.guid = {2, 2};
  p.cat = q.cat = Category::Pipe;
  p.system = 7;
  q.system = 7;
  p.parts.push_back(make_prism(0, 0, 0, 10, 0, 100));
  q.parts.push_back(make_prism(0, 30, 0, 10, 0, 100));
  Clash c;
  CHECK(!reference_pair(p, q, default_rules(), &c));
  q.system = 8;
  CHECK(reference_pair(p, q, default_rules(), &c));
  CHECK(c.kind == ClashKind::Clearance);
  CHECK_NEAR(c.value, 10.0, 1e-9);
}
