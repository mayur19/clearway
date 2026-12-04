#include <sstream>

#include "bvh/bvh.h"
#include "check.h"
#include "common/notimpl.h"
#include "engine/engine.h"
#include "exchange/exchange.h"
#include "rules/rules.h"
#include "track/track.h"

using namespace cw;

namespace {
template <class Fn>
std::string task_of(Fn fn) {
  try {
    fn();
  } catch (const NotImplemented& e) {
    return e.task();
  }
  return "";
}
}  // namespace

TEST(stubs_name_their_tasks) {
  Model m;
  std::stringstream ss;
  CHECK(task_of([&] { engine_check(m, default_rules(), {}); }) == "CW-501");
  CHECK(task_of([&] { engine_recheck(m, m, {}, default_rules(), {}); }) == "CW-705");
  CHECK(task_of([&] { Bvh::build(m, 4); }) == "CW-401");
  CHECK(task_of([&] { Bvh().candidate_pairs(100); }) == "CW-404");
  CHECK(task_of([&] { Tracker().next({}, m, {}); }) == "CW-701");
  CHECK(task_of([&] { write_exchange(m, ss); }) == "CW-202");
  CHECK(task_of([&] { read_exchange(ss); }) == "CW-201");
  CHECK(task_of([&] { load_rules_file("rules.txt"); }) == "CW-602");
}
