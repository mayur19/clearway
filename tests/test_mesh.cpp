#include "check.h"
#include "gen/gen.h"
#include "mesh/cwm.h"

using namespace cw;

namespace {
Model tiny_model() {
  GenParams g;
  g.profile = {"tiny", 1, 1, 1, 1.0};
  return gen_model(g, 0, nullptr);
}
bool same(const Model& a, const Model& b) { return encode_model(a) == encode_model(b); }
}  // namespace

TEST(cwm_round_trip) {
  GenParams g;
  g.profile = *find_profile("dev");
  Model m = gen_model(g, 0, nullptr);
  Model back = decode_model(encode_model(m));
  REQUIRE(back.elements.size() == m.elements.size());
  CHECK(same(m, back));
  CHECK(back.triangles() == m.triangles());
}

TEST(cwm_rejects_every_single_bit_flip) {
  auto bytes = encode_model(tiny_model());
  size_t missed = 0;
  for (size_t i = 0; i < bytes.size(); ++i) {
    for (int bit = 0; bit < 8; ++bit) {
      auto copy = bytes;
      copy[i] ^= static_cast<unsigned char>(1u << bit);
      try {
        decode_model(copy);
        ++missed;
      } catch (const FormatError&) {
      }
    }
  }
  CHECK(missed == 0);
}

TEST(cwm_rejects_every_truncation) {
  auto bytes = encode_model(tiny_model());
  size_t missed = 0;
  for (size_t n = 0; n < bytes.size(); ++n) {
    std::vector<unsigned char> cut(bytes.begin(), bytes.begin() + static_cast<long>(n));
    try {
      decode_model(cut);
      ++missed;
    } catch (const FormatError&) {
    }
  }
  CHECK(missed == 0);
  auto extra = bytes;
  extra.push_back(0);
  CHECK_THROWS(decode_model(extra), FormatError);
}
