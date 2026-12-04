#include "score/score.h"

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace cw {

namespace {
using Pair = std::pair<Guid, Guid>;
Pair key_of(Guid a, Guid b) {
  order_pair(a, b);
  return {a, b};
}
}  // namespace

ScoreResult score_report(const Truth& truth, const std::vector<Clash>& report) {
  ScoreResult r;
  r.truth = truth.clashes.size();
  r.reported = report.size();
  std::map<Pair, const TruthClash*> want;
  for (const auto& t : truth.clashes) want[key_of(t.a, t.b)] = &t;
  std::map<Pair, int> near;
  for (const auto& n : truth.near) near[key_of(n.a, n.b)] = 1;
  std::map<Pair, int> seen;
  for (const auto& c : report) {
    Pair k = key_of(c.a, c.b);
    if (seen[k]++ > 0) {
      ++r.false_clashes;  // duplicates count against the report
      continue;
    }
    auto it = want.find(k);
    if (it == want.end()) {
      ++r.false_clashes;
      if (near.count(k)) ++r.near_reported;
      if (r.examples.size() < 5) r.examples.push_back("false clash " + k.first.hex() + " / " + k.second.hex());
      continue;
    }
    if (it->second->kind != c.kind) {
      ++r.wrong_kind;
      if (r.examples.size() < 5) {
        r.examples.push_back(std::string("wrong kind for planted ") + plant_kind_name(it->second->plant));
      }
      continue;
    }
    ++r.found;
  }
  r.missed = r.truth - r.found - r.wrong_kind;
  for (const auto& [k, t] : want) {
    if (!seen.count(k) && r.examples.size() < 5) {
      r.examples.push_back(std::string("missed planted ") + plant_kind_name(t->plant) + " " + k.first.hex());
    }
  }
  r.false_rate = r.reported ? static_cast<double>(r.false_clashes) / static_cast<double>(r.reported) : 0.0;
  r.pass = r.missed == 0 && r.wrong_kind == 0 && r.false_rate < 0.01;
  return r;
}

std::string summarize(const ScoreResult& r) {
  char buf[256];
  std::snprintf(buf, sizeof buf, "%s found %zu/%zu, missed %zu, wrong kind %zu, false %zu (%.3f%%), near misses reported %zu",
                r.pass ? "PASS" : "FAIL", r.found, r.truth, r.missed, r.wrong_kind, r.false_clashes,
                100.0 * r.false_rate, r.near_reported);
  return buf;
}

void write_report_csv(const std::string& path, const std::vector<Clash>& report) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write " + path);
  out << "guid_a,guid_b,kind,value\n";
  for (const auto& c : report) {
    char v[64];
    std::snprintf(v, sizeof v, "%.6f", c.value);
    out << c.a.hex() << ',' << c.b.hex() << ',' << clash_kind_name(c.kind) << ',' << v << '\n';
  }
}

std::vector<Clash> read_report_csv(const std::string& path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot open " + path);
  std::string line;
  std::getline(in, line);
  if (line != "guid_a,guid_b,kind,value") throw std::runtime_error(path + ": bad header");
  std::vector<Clash> out;
  int lineno = 1;
  while (std::getline(in, line)) {
    ++lineno;
    if (line.empty()) continue;
    std::stringstream ss(line);
    std::string a, b, kind, value;
    std::getline(ss, a, ',');
    std::getline(ss, b, ',');
    std::getline(ss, kind, ',');
    std::getline(ss, value, ',');
    Clash c;
    if (!Guid::parse(a, &c.a) || !Guid::parse(b, &c.b) || !parse_clash_kind(kind, &c.kind)) {
      throw std::runtime_error(path + ":" + std::to_string(lineno) + ": bad row");
    }
    c.value = value.empty() ? 0.0 : std::stod(value);
    order_pair(c.a, c.b);
    out.push_back(c);
  }
  return out;
}

void write_truth_csv(const std::string& path, const Truth& t) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write " + path);
  out << "key,guid_a,guid_b,kind,plant\n";
  for (const auto& c : t.clashes) {
    char k[20];
    std::snprintf(k, sizeof k, "%016llx", static_cast<unsigned long long>(c.key));
    out << k << ',' << c.a.hex() << ',' << c.b.hex() << ',' << clash_kind_name(c.kind) << ','
        << plant_kind_name(c.plant) << '\n';
  }
}

}  // namespace cw
