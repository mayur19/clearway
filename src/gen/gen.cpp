#include "gen/gen.h"

#include <algorithm>

#include "common/hash.h"
#include "model/shapes.h"

namespace cw {

namespace {

constexpr double kBay = 7200;    // bay size, mm
constexpr double kStorey = 4200; // floor to floor, mm

constexpr uint64_t kTagGuid = 0x47554944;
constexpr uint64_t kTagBay = 0x424159;
constexpr uint64_t kTagPlant = 0x504c4e54;

enum Slot : int {
  kSlab = 0, kColumn, kBeamX, kBeamY, kWallX, kWallY, kDuct1, kDuct2,
  kPipe0 = 8,  // 8 pipes: slots 8..15
  kTray = 16, kHanger0 = 17,  // 3 hangers: 17..19
  kPlanted = 32,
};

Guid guid_for(uint64_t seed, int f, int bx, int by, int slot, int gen) {
  uint64_t hi = mixn(seed, kTagGuid, f, bx, by, slot, gen);
  return {hi, mix(hi, 0x5eed)};
}

}  // namespace

const std::vector<Profile>& profiles() {
  static const std::vector<Profile> p = {
      {"dev", 2, 4, 4, 0.5},
      {"small", 3, 10, 10, 0.2},
      {"medium", 6, 24, 24, 0.05},
      {"full", 26, 64, 64, 0.02},
  };
  return p;
}

const Profile* find_profile(std::string_view name) {
  for (const auto& p : profiles()) {
    if (p.name == name) return &p;
  }
  return nullptr;
}

const char* plant_kind_name(PlantKind k) {
  static const char* names[kPlantKinds] = {"hard-duct-beam", "hard-pipe-wall", "hard-thin",
                                           "contained",      "clear-pipe-tray", "clear-edge",
                                           "near-clear",     "near-edge",       "near-hard"};
  return names[static_cast<int>(k)];
}

bool plant_is_clash(PlantKind k) {
  return k != PlantKind::NearClear && k != PlantKind::NearEdge && k != PlantKind::NearHard;
}

Plant plant_for(const GenParams& g, int f, int bx, int by) {
  Plant p;
  if (f >= g.profile.floors) return p;
  uint64_t h = mixn(g.seed, kTagPlant, f, bx, by);
  if (static_cast<double>(h % 1000000) >= g.profile.plant_rate * 1e6) return p;
  p.on = true;
  p.key = mixn(g.seed, kTagPlant, f, bx, by, 1);
  p.kind = static_cast<PlantKind>((h >> 20) % kPlantKinds);
  if (!plant_is_clash(p.kind)) return p;  // near misses stay for all revisions, unchanged
  p.born = ((h >> 28) % 3 == 0) ? static_cast<int>((h >> 32) % kRevisions) : 0;
  p.dies = p.born + 1 + static_cast<int>((h >> 36) % static_cast<uint64_t>(kRevisions - p.born));
  int v = static_cast<int>((h >> 44) % 4);
  p.variant = v <= 1 ? 0 : v - 1;
  if (p.variant == 2) {
    if (p.dies - p.born >= 2) {
      int span = std::max(1, p.dies - p.born - 1);
      p.replace_at = p.born + 1 + static_cast<int>((h >> 48) % static_cast<uint64_t>(span));
    } else {
      p.variant = 0;
    }
  }
  return p;
}

void gen_bay(const GenParams& g, int f, int bx, int by, int rev, std::vector<Element>& out, Truth* truth) {
  const double ox = bx * kBay, oy = by * kBay, oz = f * kStorey;
  auto element = [&](int slot, Category c, uint32_t sys, int gen = 0) -> Element& {
    Element e;
    e.guid = guid_for(g.seed, f, bx, by, slot, gen);
    e.cat = c;
    e.system = sys;
    out.push_back(std::move(e));
    return out.back();
  };
  auto box = [&](double x0, double y0, double z0, double x1, double y1, double z1) {
    return make_box({ox + x0, oy + y0, oz + z0}, {ox + x1, oy + y1, oz + z1});
  };

  element(kSlab, Category::Slab, 0).parts.push_back(box(0, 0, 0, kBay, kBay, 250));
  if (f == g.profile.floors) return;  // roof layer: slab only

  const uint64_t hb = mixn(g.seed, kTagBay, f, bx, by);
  const Plant plant = plant_for(g, f, bx, by);
  const bool wall_x = (hb & 1) || (plant.on && plant.kind == PlantKind::HardPipeWall);
  const bool wall_y = (hb >> 1) & 1;

  element(kColumn, Category::Column, 0).parts.push_back(box(0, 0, 250, 400, 400, kStorey));
  element(kBeamX, Category::Beam, 0).parts.push_back(box(400, 50, 3600, kBay, 350, kStorey));
  element(kBeamY, Category::Beam, 0).parts.push_back(box(50, 400, 3600, 350, kBay, kStorey));
  if (wall_x) element(kWallX, Category::Wall, 0).parts.push_back(box(600, 3550, 250, 6600, 3650, 3000));
  if (wall_y) element(kWallY, Category::Wall, 0).parts.push_back(box(3550, 600, 250, 3650, 3400, 3000));
  element(kDuct1, Category::Duct, 1).parts.push_back(box(0, 1000, 3100, kBay, 1800, 3500));
  element(kDuct2, Category::Duct, 2).parts.push_back(box(0, 2400, 3150, kBay, 3000, 3450));
  for (int i = 0; i < 8; ++i) {
    double r = 25 + 10 * static_cast<double>((hb >> (8 + 4 * i)) % 6);
    element(kPipe0 + i, Category::Pipe, 100 + i)
        .parts.push_back(make_prism(0, oy + 4000 + 350 * i, oz + 3300, r, ox, ox + kBay));
  }
  {
    Element& tray = element(kTray, Category::Tray, 200);
    tray.parts.push_back(box(0, 6600, 3200, kBay, 7000, 3215));
    tray.parts.push_back(box(0, 6600, 3215, kBay, 6615, 3300));
    tray.parts.push_back(box(0, 6985, 3215, kBay, 7000, 3300));
  }
  element(kHanger0 + 0, Category::Hanger, 0).parts.push_back(box(3590, 1390, 3500, 3610, 1410, kStorey));
  element(kHanger0 + 1, Category::Hanger, 0).parts.push_back(box(3590, 2690, 3450, 3610, 2710, kStorey));
  element(kHanger0 + 2, Category::Hanger, 0).parts.push_back(box(3590, 6790, 3215, 3610, 6810, kStorey));

  const bool is_clash = plant.on && plant_is_clash(plant.kind);
  if (!plant.on || (is_clash && !plant.alive(rev))) return;

  const double dx = plant.variant == 1 ? 15.0 * (rev - plant.born) : 0.0;
  const int gen = (plant.variant == 2 && rev >= plant.replace_at) ? 1 : 0;
  int partner = kBeamX;
  ClashKind kind = ClashKind::Hard;
  auto pipe_under_tray = [&](double gap) {
    Element& e = element(kPlanted, Category::Pipe, 903, gen);
    e.parts.push_back(make_prism(0, oy + 6800, oz + 3200 - gap - 25, 25, ox + 1000 + dx, ox + 3000 + dx));
    partner = kTray;
    kind = ClashKind::Clearance;
  };
  switch (plant.kind) {
    case PlantKind::HardDuctBeam:
      element(kPlanted, Category::Duct, 900, gen).parts.push_back(box(4800 + dx, 100, 3550, 5200 + dx, 900, 3750));
      break;
    case PlantKind::HardThin:
      element(kPlanted, Category::Duct, 900, gen).parts.push_back(box(4800 + dx, 100, 3100, 5200 + dx, 900, 3602));
      break;
    case PlantKind::NearHard:
      element(kPlanted, Category::Duct, 900, gen).parts.push_back(box(4800, 100, 3100, 5200, 900, 3600.5));
      break;
    case PlantKind::HardPipeWall:
      element(kPlanted, Category::Pipe, 901, gen)
          .parts.push_back(make_prism(1, ox + 2000 + dx, oz + 2500, 40, oy + 3000, oy + 3800));
      partner = kWallX;
      break;
    case PlantKind::Contained:
      element(kPlanted, Category::Pipe, 902, gen)
          .parts.push_back(make_prism(0, oy + 1400, oz + 3300, 50, ox + 2000 + dx, ox + 2600 + dx));
      partner = kDuct1;
      break;
    case PlantKind::ClearPipeTray: pipe_under_tray(30); break;
    case PlantKind::ClearEdge: pipe_under_tray(49); break;
    case PlantKind::NearClear: pipe_under_tray(60); break;
    case PlantKind::NearEdge: pipe_under_tray(51); break;
  }
  if (!truth) return;
  Guid a = out.back().guid;
  Guid b = guid_for(g.seed, f, bx, by, partner, 0);
  order_pair(a, b);
  if (is_clash) truth->clashes.push_back({plant.key, a, b, kind, plant.kind});
  else truth->near.push_back({a, b, plant.kind});
}

namespace {
template <class Fn>
void for_each_bay(const GenParams& g, Fn fn) {
  const auto& p = g.profile;
  for (int f = 0; f <= p.floors; ++f) {
    for (int by = 0; by < p.ny; ++by) {
      for (int bx = 0; bx < p.nx; ++bx) fn(f, bx, by);
    }
  }
}
}  // namespace

Model gen_model(const GenParams& g, int rev, Truth* truth) {
  Model m;
  for_each_bay(g, [&](int f, int bx, int by) { gen_bay(g, f, bx, by, rev, m.elements, truth); });
  return m;
}

Truth gen_truth(const GenParams& g, int rev) {
  Truth t;
  std::vector<Element> scratch;
  for_each_bay(g, [&](int f, int bx, int by) {
    if (!plant_for(g, f, bx, by).on) return;
    scratch.clear();
    gen_bay(g, f, bx, by, rev, scratch, &t);
  });
  return t;
}

GenStats gen_count(const GenParams& g, int rev) {
  GenStats s;
  Truth t;
  std::vector<Element> scratch;
  for_each_bay(g, [&](int f, int bx, int by) {
    scratch.clear();
    gen_bay(g, f, bx, by, rev, scratch, &t);
    if (f < g.profile.floors) ++s.bays;
    s.elements += scratch.size();
    for (const auto& e : scratch) s.triangles += e.triangles();
  });
  s.clashes = t.clashes.size();
  s.near_misses = t.near.size();
  return s;
}

}  // namespace cw
