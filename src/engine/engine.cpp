#include "engine/engine.h"

#include "common/notimpl.h"

namespace cw {

std::vector<Clash> engine_check(const Model&, const Rules&, const EngineOptions&) {
  not_implemented("CW-501", "clash engine");
}

std::vector<Clash> engine_recheck(const Model&, const Model&, const std::vector<Clash>&, const Rules&,
                                  const EngineOptions&) {
  not_implemented("CW-705", "incremental re-check between revisions");
}

}  // namespace cw
