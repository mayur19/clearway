// cwgen: generate a building model and its ground truth.
//   cwgen --profile dev --rev 0 --out dev.cwm --truth dev-truth.csv
//   cwgen --profile full --count        (counts only, no files)
#include <chrono>
#include <cstdio>
#include <fstream>

#include "cli.h"
#include "mesh/cwm.h"
#include "score/score.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  int rev = cli::revision(argc, argv);
  auto t0 = std::chrono::steady_clock::now();
  if (cli::flag(argc, argv, "--count")) {
    GenStats s = gen_count(g, rev);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("profile %s rev %d: %llu bays, %llu elements, %llu triangles, %llu planted clashes, %llu near misses (%.1f s)\n",
                g.profile.name.c_str(), rev, (unsigned long long)s.bays, (unsigned long long)s.elements,
                (unsigned long long)s.triangles, (unsigned long long)s.clashes, (unsigned long long)s.near_misses, secs);
    return 0;
  }
  std::string out = cli::arg(argc, argv, "--out");
  std::string truth_path = cli::arg(argc, argv, "--truth");
  if (out.empty()) {
    std::fprintf(stderr, "usage: cwgen --profile P --rev R --out model.cwm [--truth truth.csv] | --count\n");
    return 2;
  }
  // Stream bay by bay so the full profile never holds the whole model.
  std::vector<unsigned char> bytes;
  CwmEncoder enc(&bytes);
  std::ofstream file(out, std::ios::binary);
  if (!file) {
    std::fprintf(stderr, "cannot write %s\n", out.c_str());
    return 1;
  }
  enc.begin();
  Truth truth;
  std::vector<Element> bay;
  for (int f = 0; f <= g.profile.floors; ++f) {
    for (int by = 0; by < g.profile.ny; ++by) {
      for (int bx = 0; bx < g.profile.nx; ++bx) {
        bay.clear();
        gen_bay(g, f, bx, by, rev, bay, &truth);
        for (const auto& e : bay) enc.add(e);
        if (bytes.size() > (64u << 20)) {
          file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
          bytes.clear();
        }
      }
    }
  }
  enc.finish();
  file.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
  if (!truth_path.empty()) write_truth_csv(truth_path, truth);
  double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  std::printf("wrote %llu elements to %s, %zu planted clashes (%.1f s)\n", (unsigned long long)enc.elements(),
              out.c_str(), truth.clashes.size(), secs);
  return 0;
}
