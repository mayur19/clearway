// cwbench: measures what can be measured and lists every budget in
// bench/budgets.json. A budget only counts as met when it was measured on
// the full profile on a 4-core machine; anything else is NOT ELIGIBLE and
// shown for information.
#include <chrono>
#include <cstdio>
#include <map>
#include <thread>

#include "cli.h"
#include "common/json.h"
#include "mesh/cwm.h"

using namespace cw;

namespace {

double seconds_since(std::chrono::steady_clock::time_point t0) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

// Generate every bay and encode it into a reusable buffer, single thread.
double measure_generate(const GenParams& g, uint64_t* elements) {
  auto t0 = std::chrono::steady_clock::now();
  std::vector<unsigned char> sink;
  CwmEncoder enc(&sink);
  enc.begin();
  std::vector<Element> bay;
  for (int f = 0; f <= g.profile.floors; ++f) {
    for (int by = 0; by < g.profile.ny; ++by) {
      for (int bx = 0; bx < g.profile.nx; ++bx) {
        bay.clear();
        gen_bay(g, f, bx, by, 0, bay, nullptr);
        for (const auto& e : bay) enc.add(e);
        if (sink.size() > (32u << 20)) sink.clear();
      }
    }
  }
  enc.finish();
  *elements = enc.elements();
  return seconds_since(t0);
}

double measure_decode_mb_s() {
  GenParams g;
  g.profile = *find_profile("medium");
  auto bytes = encode_model(gen_model(g, 0, nullptr));
  auto t0 = std::chrono::steady_clock::now();
  int reps = 0;
  size_t elements = 0;
  while (seconds_since(t0) < 2.0) {
    elements += decode_model(bytes).elements.size();
    ++reps;
  }
  double secs = seconds_since(t0);
  return static_cast<double>(bytes.size()) * reps / secs / 1e6 + (elements == 0 ? 0 : 0);
}

}  // namespace

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  const unsigned cores = std::thread::hardware_concurrency();
  const std::string path = cli::arg(argc, argv, "--budgets", "bench/budgets.json");
  json::Value doc = json::parse_file(path);

  std::map<std::string, double> measured;
  uint64_t elements = 0;
  measured["B08"] = measure_generate(g, &elements);
  measured["B09"] = measure_decode_mb_s();

  const bool eligible_machine = cores == 4;
  std::printf("profile %s, %u hardware threads%s\n", g.profile.name.c_str(), cores,
              eligible_machine ? "" : " (budgets need exactly 4: results are indicative)");
  int met = 0, total = 0;
  for (const auto& b : doc.at("budgets").arr) {
    ++total;
    const std::string id = b.at("id").str;
    const std::string scale = b.string_or("scale", "full");
    const double limit = b.at("limit").num;
    const std::string unit = b.string_or("unit", "");
    const bool at_most = b.string_or("direction", "max") == "max";
    auto it = measured.find(id);
    std::string verdict;
    char value[64] = "-";
    if (it == measured.end()) {
      verdict = "BLOCKED by " + b.string_or("task", "?");
    } else {
      std::snprintf(value, sizeof value, "%.2f %s", it->second, unit.c_str());
      bool ok = at_most ? it->second <= limit : it->second >= limit;
      bool right_scale = scale == "any" || scale == g.profile.name || (id == "B09" && scale == "medium");
      if (!right_scale || !eligible_machine) verdict = std::string(ok ? "would meet" : "misses") + ", NOT ELIGIBLE";
      else if (ok) {
        verdict = "MET";
        ++met;
      } else verdict = "MISSED";
    }
    std::printf("  %-4s %-46s %s %8.1f %-6s measured %-14s %s\n", id.c_str(), b.at("name").str.c_str(),
                at_most ? "<=" : ">=", limit, unit.c_str(), value, verdict.c_str());
  }
  std::printf("budgets met: %d / %d (generator wrote %llu elements)\n", met, total, (unsigned long long)elements);
  return 0;
}
