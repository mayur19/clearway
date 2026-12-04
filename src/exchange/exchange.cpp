#include "exchange/exchange.h"

#include <cstdio>
#include <string>

#include "common/hash.h"
#include "common/notimpl.h"
#include "mesh/cwm.h"

namespace cw {

void write_exchange(const Model&, std::ostream&) { not_implemented("CW-202", "exchange file writer"); }

Model read_exchange(std::istream&) { not_implemented("CW-201", "exchange file reader"); }

std::string canonical_digest(const Model& m) {
  auto bytes = encode_model(m);
  char buf[24];
  std::snprintf(buf, sizeof buf, "%016llx", static_cast<unsigned long long>(fnv1a64(bytes.data(), bytes.size())));
  return buf;
}

}  // namespace cw
