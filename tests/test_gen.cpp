#include <map>
#include <set>

#include "check.h"
#include "common/hash.h"
#include "gen/gen.h"
#include "mesh/cwm.h"
#include "score/score.h"

using namespace cw;

constexpr uint64_t PINNED_DEV_DIGEST = 0xd0c06a7b6e2f1d05ull;
constexpr uint64_t PINNED_DEV_TRUTH = 0x49cbba0e11c450a9ull;

namespace {
GenParams params(const char* name) {
  GenParams g;
  g.profile = *find_profile(name);
  return g;
}
uint64_t digest(const Model& m) {
  auto b = encode_model(m);
  return fnv1a64(b.data(), b.size());
}
uint64_t truth_digest(const Truth& t) {
  uint64_t h = 0xcbf29ce484222325ull;
  for (const auto& c : t.clashes) {
    uint64_t v[5] = {c.key, c.a.hi, c.a.lo, c.b.hi ^ c.b.lo, static_cast<uint64_t>(c.kind)};
    h = fnv1a64(v, sizeof v, h);
  }
  return h;
}
}  // namespace

TEST(generator_is_deterministic) {
  auto g = params("dev");
  for (int r : {0, 5, 9}) CHECK(digest(gen_model(g, r, nullptr)) == digest(gen_model(g, r, nullptr)));
}

TEST(generator_dev_output_is_pinned) {
  // If this changes, every published result for the profiles changes too.
  auto g = params("dev");
  Truth t;
  Model m = gen_model(g, 0, &t);
  std::printf("    dev rev 0: %zu elements, %zu triangles, digest %016llx, truth %016llx\n", m.elements.size(),
              m.triangles(), (unsigned long long)digest(m), (unsigned long long)truth_digest(t));
  CHECK(digest(m) == PINNED_DEV_DIGEST);
  CHECK(truth_digest(t) == PINNED_DEV_TRUTH);
}

TEST(any_bay_can_be_generated_alone) {
  auto g = params("small");
  for (int rev : {0, 4}) {
    Model whole = gen_model(g, rev, nullptr);
    std::vector<Element> pieces;
    for (int f = 0; f <= g.profile.floors; ++f) {
      for (int by = 0; by < g.profile.ny; ++by) {
        for (int bx = 0; bx < g.profile.nx; ++bx) gen_bay(g, f, bx, by, rev, pieces, nullptr);
      }
    }
    Model m;
    m.elements = std::move(pieces);
    CHECK(digest(m) == digest(whole));
  }
}

TEST(guids_are_unique) {
  auto g = params("small");
  for (int rev = 0; rev < kRevisions; ++rev) {
    Model m = gen_model(g, rev, nullptr);
    std::set<Guid> seen;
    for (const auto& e : m.elements) CHECK(seen.insert(e.guid).second);
  }
}

TEST(plants_cover_every_kind_and_live_in_one_stretch) {
  auto g = params("small");
  std::map<uint64_t, std::vector<int>> alive;
  std::set<int> kinds;
  int replaced = 0, moved = 0;
  for (int rev = 0; rev < kRevisions; ++rev) {
    Truth t = gen_truth(g, rev);
    for (const auto& c : t.clashes) {
      alive[c.key].push_back(rev);
      kinds.insert(static_cast<int>(c.plant));
    }
    for (const auto& n : t.near) kinds.insert(static_cast<int>(n.plant));
  }
  CHECK(kinds.size() == static_cast<size_t>(kPlantKinds));
  for (const auto& [key, revs] : alive) {
    for (size_t i = 1; i < revs.size(); ++i) CHECK(revs[i] == revs[i - 1] + 1);
  }
  for (int f = 0; f < g.profile.floors; ++f) {
    for (int by = 0; by < g.profile.ny; ++by) {
      for (int bx = 0; bx < g.profile.nx; ++bx) {
        Plant p = plant_for(g, f, bx, by);
        if (p.variant == 1) ++moved;
        if (p.variant == 2) {
          ++replaced;
          CHECK(p.replace_at > p.born && p.replace_at < p.dies);
        }
      }
    }
  }
  CHECK(moved > 0);
  CHECK(replaced > 0);
}

TEST(replaced_plant_changes_guid_but_keeps_key) {
  auto g = params("small");
  int checked = 0;
  for (int f = 0; f < g.profile.floors && checked < 5; ++f) {
    for (int by = 0; by < g.profile.ny; ++by) {
      for (int bx = 0; bx < g.profile.nx; ++bx) {
        Plant p = plant_for(g, f, bx, by);
        if (p.variant != 2) continue;
        std::vector<Element> before, after;
        Truth tb, ta;
        gen_bay(g, f, bx, by, p.replace_at - 1, before, &tb);
        gen_bay(g, f, bx, by, p.replace_at, after, &ta);
        REQUIRE(tb.clashes.size() == 1 && ta.clashes.size() == 1);
        CHECK(tb.clashes[0].key == ta.clashes[0].key);
        CHECK(before.back().guid != after.back().guid);
        ++checked;
      }
    }
  }
  CHECK(checked > 0);
}

TEST(dev_profile_counts) {
  GenStats s = gen_count(params("dev"), 0);
  CHECK(s.bays == 32);
  CHECK(s.elements > 600 && s.elements < 700);
  CHECK(s.clashes > 0);
  CHECK(s.near_misses > 0);
}
