// The Clearway mesh file (.cwm): the engine's own fast format for generated
// and imported models. Layout is in docs/SPEC.md §4. Every chunk carries a
// checksum and the footer repeats the element count, so a flipped bit or a
// truncated file is always rejected rather than read as a different model.
#pragma once
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "model/element.h"

namespace cw {

struct FormatError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

constexpr uint32_t kCwmVersion = 1;
constexpr uint32_t kChunkElements = 4096;

// Writes to any byte sink. The sink sees the exact file bytes.
class CwmEncoder {
 public:
  explicit CwmEncoder(std::vector<unsigned char>* sink) : out_(sink) {}
  void begin();
  void add(const Element& e);
  void finish();
  uint64_t elements() const { return total_; }

 private:
  void flush_chunk();
  std::vector<unsigned char>* out_;
  std::vector<unsigned char> chunk_;
  uint32_t in_chunk_ = 0;
  uint64_t total_ = 0;
  uint64_t chunk_sums_ = 0xcbf29ce484222325ull;
};

std::vector<unsigned char> encode_model(const Model& m);
Model decode_model(const std::vector<unsigned char>& bytes);

void write_model_file(const std::string& path, const Model& m);
Model read_model_file(const std::string& path);

}  // namespace cw
