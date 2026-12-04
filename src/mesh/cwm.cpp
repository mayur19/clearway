#include "mesh/cwm.h"

#include <bit>
#include <cmath>
#include <cstring>
#include <iterator>

#include "common/hash.h"

namespace cw {

static_assert(std::endian::native == std::endian::little, "cwm codec assumes a little-endian host");

namespace {

constexpr uint32_t kMagicFile = 0x314d5743;   // "CWM1"
constexpr uint32_t kMagicChunk = 0x4b4e4843;  // "CHNK"
constexpr uint32_t kMagicEnd = 0x444e4543;    // "CEND"
constexpr uint32_t kMaxParts = 1024;
constexpr uint32_t kMaxVerts = 1u << 20;
constexpr uint32_t kMaxTris = 1u << 21;

template <class T>
void put(std::vector<unsigned char>& b, T v) {
  unsigned char tmp[sizeof(T)];
  std::memcpy(tmp, &v, sizeof(T));
  b.insert(b.end(), tmp, tmp + sizeof(T));
}

class Reader {
 public:
  Reader(const unsigned char* p, size_t n) : p_(p), n_(n) {}
  template <class T>
  T get() {
    if (n_ - i_ < sizeof(T)) throw FormatError("cwm: truncated");
    T v;
    std::memcpy(&v, p_ + i_, sizeof(T));
    i_ += sizeof(T);
    return v;
  }
  const unsigned char* here() const { return p_ + i_; }
  size_t left() const { return n_ - i_; }
  void skip(size_t k) {
    if (left() < k) throw FormatError("cwm: truncated");
    i_ += k;
  }

 private:
  const unsigned char* p_;
  size_t n_;
  size_t i_ = 0;
};

Element read_element(Reader& r) {
  Element e;
  e.guid.hi = r.get<uint64_t>();
  e.guid.lo = r.get<uint64_t>();
  auto cat = r.get<uint8_t>();
  if (cat >= kCategoryCount) throw FormatError("cwm: unknown category");
  e.cat = static_cast<Category>(cat);
  e.system = r.get<uint32_t>();
  auto nparts = r.get<uint16_t>();
  if (nparts == 0 || nparts > kMaxParts) throw FormatError("cwm: bad part count");
  e.parts.resize(nparts);
  for (auto& p : e.parts) {
    auto nv = r.get<uint32_t>();
    auto nt = r.get<uint32_t>();
    if (nv < 4 || nv > kMaxVerts || nt < 4 || nt > kMaxTris) throw FormatError("cwm: bad part size");
    p.v.resize(nv);
    for (auto& v : p.v) {
      v.x = r.get<double>();
      v.y = r.get<double>();
      v.z = r.get<double>();
      if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) {
        throw FormatError("cwm: non-finite vertex");
      }
    }
    p.t.resize(nt);
    for (auto& t : p.t) {
      for (auto& i : t) {
        i = r.get<uint32_t>();
        if (i >= nv) throw FormatError("cwm: triangle index out of range");
      }
    }
  }
  return e;
}

}  // namespace

void CwmEncoder::begin() {
  put(*out_, kMagicFile);
  put(*out_, kCwmVersion);
}

void CwmEncoder::add(const Element& e) {
  auto& b = chunk_;
  put(b, e.guid.hi);
  put(b, e.guid.lo);
  put(b, static_cast<uint8_t>(e.cat));
  put(b, e.system);
  put(b, static_cast<uint16_t>(e.parts.size()));
  for (const auto& p : e.parts) {
    put(b, static_cast<uint32_t>(p.v.size()));
    put(b, static_cast<uint32_t>(p.t.size()));
    for (const auto& v : p.v) {
      put(b, v.x);
      put(b, v.y);
      put(b, v.z);
    }
    for (const auto& t : p.t) {
      for (auto i : t) put(b, i);
    }
  }
  ++in_chunk_;
  ++total_;
  if (in_chunk_ == kChunkElements) flush_chunk();
}

void CwmEncoder::flush_chunk() {
  if (in_chunk_ == 0) return;
  uint64_t sum = fnv1a64(chunk_.data(), chunk_.size());
  put(*out_, kMagicChunk);
  put(*out_, in_chunk_);
  put(*out_, static_cast<uint64_t>(chunk_.size()));
  put(*out_, sum);
  out_->insert(out_->end(), chunk_.begin(), chunk_.end());
  chunk_sums_ = fnv1a64(&sum, sizeof sum, chunk_sums_);
  chunk_.clear();
  in_chunk_ = 0;
}

void CwmEncoder::finish() {
  flush_chunk();
  put(*out_, kMagicEnd);
  put(*out_, total_);
  put(*out_, chunk_sums_);
}

std::vector<unsigned char> encode_model(const Model& m) {
  std::vector<unsigned char> out;
  CwmEncoder enc(&out);
  enc.begin();
  for (const auto& e : m.elements) enc.add(e);
  enc.finish();
  return out;
}

Model decode_model(const std::vector<unsigned char>& bytes) {
  Reader r(bytes.data(), bytes.size());
  if (r.get<uint32_t>() != kMagicFile) throw FormatError("cwm: not a cwm file");
  if (r.get<uint32_t>() != kCwmVersion) throw FormatError("cwm: unsupported version");
  Model m;
  uint64_t sums = 0xcbf29ce484222325ull;
  for (;;) {
    auto magic = r.get<uint32_t>();
    if (magic == kMagicEnd) break;
    if (magic != kMagicChunk) throw FormatError("cwm: bad chunk marker");
    auto count = r.get<uint32_t>();
    auto size = r.get<uint64_t>();
    auto sum = r.get<uint64_t>();
    if (count == 0 || count > kChunkElements) throw FormatError("cwm: bad chunk count");
    if (size > r.left()) throw FormatError("cwm: truncated chunk");
    if (fnv1a64(r.here(), static_cast<size_t>(size)) != sum) throw FormatError("cwm: chunk checksum mismatch");
    Reader cr(r.here(), static_cast<size_t>(size));
    for (uint32_t i = 0; i < count; ++i) m.elements.push_back(read_element(cr));
    if (cr.left() != 0) throw FormatError("cwm: chunk has trailing bytes");
    r.skip(static_cast<size_t>(size));
    sums = fnv1a64(&sum, sizeof sum, sums);
  }
  if (r.get<uint64_t>() != m.elements.size()) throw FormatError("cwm: element count mismatch");
  if (r.get<uint64_t>() != sums) throw FormatError("cwm: footer checksum mismatch");
  if (r.left() != 0) throw FormatError("cwm: trailing bytes after footer");
  return m;
}

void write_model_file(const std::string& path, const Model& m) {
  auto bytes = encode_model(m);
  std::ofstream out(path, std::ios::binary);
  if (!out) throw FormatError("cwm: cannot write " + path);
  out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

Model read_model_file(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw FormatError("cwm: cannot open " + path);
  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  return decode_model(bytes);
}

}  // namespace cw
