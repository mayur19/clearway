// Seeded building generator. A building is a grid of structural bays on
// several floors; each bay holds a slab, a column, two beams, partition
// walls and a ceiling void full of ducts, pipes, a cable tray and hangers.
// The base layout is clash-free under the default rules. A deterministic
// subset of bays receives one planted element that either clashes (the
// ground truth) or comes deliberately close without clashing (near misses
// that must not be reported). See docs/SPEC.md §5.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "model/clash.h"
#include "model/element.h"

namespace cw {

constexpr int kRevisions = 10;

struct Profile {
  std::string name;
  int floors, nx, ny;
  double plant_rate;  // share of bays that receive a planted element
};

const Profile* find_profile(std::string_view name);
const std::vector<Profile>& profiles();

struct GenParams {
  uint64_t seed = 20261204;
  Profile profile;
};

enum class PlantKind : uint8_t {
  HardDuctBeam,   // duct pushed 150 mm into a beam
  HardPipeWall,   // pipe straight through a partition wall
  HardThin,       // duct 2 mm into a beam: just over the 1 mm tolerance
  Contained,      // pipe entirely inside a duct, no surfaces cross
  ClearPipeTray,  // pipe 30 mm under a tray that needs 50 mm
  ClearEdge,      // pipe 49 mm under a tray that needs 50 mm
  NearClear,      // pipe 60 mm under a tray: fine
  NearEdge,       // pipe 51 mm under a tray: fine
  NearHard,       // duct 0.5 mm into a beam: inside the tolerance, fine
};
constexpr int kPlantKinds = 9;
const char* plant_kind_name(PlantKind k);
bool plant_is_clash(PlantKind k);

struct TruthClash {
  uint64_t key;  // stable across revisions, even when an element is re-created
  Guid a, b;
  ClashKind kind;
  PlantKind plant;
};

struct NearMiss {
  Guid a, b;
  PlantKind plant;
};

struct Truth {
  std::vector<TruthClash> clashes;
  std::vector<NearMiss> near;
};

// How a planted clash lives across the ten revisions.
struct Plant {
  bool on = false;
  PlantKind kind = PlantKind::HardDuctBeam;
  uint64_t key = 0;
  int born = 0, dies = kRevisions;  // alive for born <= rev < dies
  int variant = 0;                  // 0 same, 1 moves 15 mm per revision, 2 re-created with a new id
  int replace_at = kRevisions;      // first revision with the re-created id
  bool alive(int rev) const { return on && rev >= born && rev < dies; }
};

Plant plant_for(const GenParams& g, int floor, int bx, int by);

// Elements of one bay at one revision. floor == profile.floors gives the
// roof slab layer.
void gen_bay(const GenParams& g, int floor, int bx, int by, int rev, std::vector<Element>& out, Truth* truth);

Model gen_model(const GenParams& g, int rev, Truth* truth);
Truth gen_truth(const GenParams& g, int rev);

struct GenStats {
  uint64_t bays = 0, elements = 0, triangles = 0, clashes = 0, near_misses = 0;
};
GenStats gen_count(const GenParams& g, int rev);

}  // namespace cw
