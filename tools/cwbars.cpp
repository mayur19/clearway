// cwbars: every bar in one table.
//   ground truth   the reference checker reproduces the planted clashes
//   accuracy       the engine finds every planted clash, < 1% false
//   tracking       clash ids and statuses carry across ten revisions
//   round trip     lossless exchange-format round trips, both directions
//   budgets        see cwbench; listed here for the count
// The ground-truth check covers dev and small in every revision and medium
// in revision 0; --quick runs dev only.
#include <cstdio>
#include <sstream>

#include "cli.h"
#include "common/json.h"
#include "common/notimpl.h"
#include "engine/engine.h"
#include "exchange/exchange.h"
#include "ref/reference.h"
#include "score/score.h"
#include "track/track.h"

using namespace cw;

namespace {

struct Row {
  std::string name;
  int pass = 0, total = 0;
  std::string note;
};

void print(const Row& r) {
  std::printf("  %-34s %6d / %-6d %s\n", r.name.c_str(), r.pass, r.total, r.note.c_str());
}

// Probe a stub once on a tiny model; returns the blocking task or "".
template <class Fn>
std::string blocked_by(Fn fn) {
  try {
    fn();
  } catch (const NotImplemented& e) {
    return e.task();
  }
  return "";
}

}  // namespace

int main(int argc, char** argv) {
  const bool quick = cli::flag(argc, argv, "--quick");
  const std::string budgets_path = cli::arg(argc, argv, "--budgets", "bench/budgets.json");
  std::printf("Clearway bars\n");

  Row truth{"ground truth (reference vs plants)", 0, 0, ""};
  for (const char* name : {"dev", "small", "medium"}) {
    const bool is_medium = std::string(name) == "medium";
    if (quick && std::string(name) != "dev") continue;
    GenParams g;
    g.profile = *find_profile(name);
    for (int r = 0; r < (is_medium ? 1 : kRevisions); ++r) {
      Truth t;
      Model m = gen_model(g, r, &t);
      auto s = score_report(t, reference_check(m, default_rules()));
      ++truth.total;
      if (s.pass) ++truth.pass;
      else std::printf("    %s rev %d: %s\n", name, r, summarize(s).c_str());
    }
  }
  print(truth);

  GenParams dev;
  dev.profile = *find_profile("dev");
  Model tiny = gen_model(dev, 0, nullptr);

  Row acc{"accuracy (engine, 4 profiles x 10)", 0, 0, ""};
  std::string task = blocked_by([&] { engine_check(tiny, default_rules(), {}); });
  for (const auto& p : profiles()) {
    GenParams g;
    g.profile = p;
    for (int r = 0; r < kRevisions; ++r) {
      ++acc.total;
      if (!task.empty()) continue;
      Truth t;
      Model m = gen_model(g, r, &t);
      if (score_report(t, engine_check(m, default_rules(), {})).pass) ++acc.pass;
    }
  }
  if (!task.empty()) acc.note = "blocked by " + task;
  print(acc);

  Row trk{"tracking (10 revisions, 4 profiles)", 0, static_cast<int>(profiles().size()), ""};
  task = blocked_by([&] { Tracker().next({}, tiny, {}); });
  trk.note = task.empty() ? "run cwtrack per profile" : "blocked by " + task;
  print(trk);

  Row rt{"round trip (4 profiles x 2 ways)", 0, static_cast<int>(profiles().size()) * 2, ""};
  task = blocked_by([&] {
    std::stringstream ss;
    write_exchange(tiny, ss);
    read_exchange(ss);
  });
  rt.note = task.empty() ? "run cwround per profile" : "blocked by " + task;
  print(rt);

  try {
    auto b = json::parse_file(budgets_path);
    Row bud{"budgets (full scale, 4 cores)", 0, static_cast<int>(b.at("budgets").arr.size()), "measure with cwbench"};
    print(bud);
  } catch (const std::exception& e) {
    std::printf("  budgets: %s\n", e.what());
  }
  return 0;
}
