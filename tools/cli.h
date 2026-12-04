// Tiny argument helper shared by the command-line tools.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

#include "gen/gen.h"

namespace cw::cli {

inline std::string arg(int argc, char** argv, const std::string& name, const std::string& fallback = "") {
  for (int i = 1; i + 1 < argc; ++i) {
    if (name == argv[i]) return argv[i + 1];
  }
  return fallback;
}

inline bool flag(int argc, char** argv, const std::string& name) {
  for (int i = 1; i < argc; ++i) {
    if (name == argv[i]) return true;
  }
  return false;
}

inline GenParams params(int argc, char** argv) {
  std::string name = arg(argc, argv, "--profile", "dev");
  const Profile* p = find_profile(name);
  if (!p) {
    std::fprintf(stderr, "unknown profile %s (dev, small, medium, full)\n", name.c_str());
    std::exit(2);
  }
  GenParams g;
  g.profile = *p;
  g.seed = std::strtoull(arg(argc, argv, "--seed", "20261204").c_str(), nullptr, 10);
  return g;
}

inline int revision(int argc, char** argv) {
  int r = std::atoi(arg(argc, argv, "--rev", "0").c_str());
  if (r < 0 || r >= kRevisions) {
    std::fprintf(stderr, "--rev must be 0..%d\n", kRevisions - 1);
    std::exit(2);
  }
  return r;
}

}  // namespace cw::cli
