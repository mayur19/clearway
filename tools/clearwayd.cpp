// clearwayd: local server for the viewer. Serves web/ and a small JSON API
// over the dev profile.
//   clearwayd --port 8137 --web web
#include <cstdio>
#include <fstream>
#include <sstream>

#include "cli.h"
#include "ref/reference.h"
#include "server/http.h"

using namespace cw;

namespace {

std::string read_file(const std::string& path, bool* ok) {
  std::ifstream in(path, std::ios::binary);
  *ok = static_cast<bool>(in);
  std::stringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

std::string type_for(const std::string& path) {
  if (path.ends_with(".html")) return "text/html; charset=utf-8";
  if (path.ends_with(".js")) return "text/javascript";
  if (path.ends_with(".css")) return "text/css";
  return "application/octet-stream";
}

std::string box_json(const AABB& b) {
  char buf[200];
  std::snprintf(buf, sizeof buf, "[%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", b.lo.x, b.lo.y, b.lo.z, b.hi.x, b.hi.y, b.hi.z);
  return buf;
}

}  // namespace

int main(int argc, char** argv) {
  int port = std::atoi(cli::arg(argc, argv, "--port", "8137").c_str());
  std::string web = cli::arg(argc, argv, "--web", "web");
  GenParams g;
  g.profile = *find_profile("dev");

  auto handler = [&](const HttpRequest& req) -> HttpResponse {
    if (req.method != "GET") return {405, "application/json", "{\"error\":\"GET only\"}"};
    int rev = std::atoi(query_param(req.query, "rev").c_str());
    if (rev < 0 || rev >= kRevisions) rev = 0;
    if (req.path == "/api/summary") {
      GenStats s = gen_count(g, rev);
      std::ostringstream o;
      o << "{\"profile\":\"dev\",\"rev\":" << rev << ",\"floors\":" << g.profile.floors << ",\"elements\":" << s.elements
        << ",\"triangles\":" << s.triangles << ",\"planted\":" << s.clashes << "}";
      return {200, "application/json", o.str()};
    }
    if (req.path == "/api/plan") {
      int floor = std::atoi(query_param(req.query, "floor").c_str());
      std::vector<Element> els;
      for (int by = 0; by < g.profile.ny; ++by) {
        for (int bx = 0; bx < g.profile.nx; ++bx) gen_bay(g, floor, bx, by, rev, els, nullptr);
      }
      std::ostringstream o;
      o << "{\"elements\":[";
      for (size_t i = 0; i < els.size(); ++i) {
        o << (i ? "," : "") << "{\"id\":\"" << els[i].guid.hex() << "\",\"cat\":\"" << category_name(els[i].cat)
          << "\",\"box\":" << box_json(els[i].bounds()) << "}";
      }
      o << "]}";
      return {200, "application/json", o.str()};
    }
    if (req.path == "/api/clashes") {
      Model m = gen_model(g, rev, nullptr);
      auto clashes = reference_check(m, default_rules());
      std::ostringstream o;
      o << "{\"source\":\"reference\",\"clashes\":[";
      for (size_t i = 0; i < clashes.size(); ++i) {
        const auto& c = clashes[i];
        o << (i ? "," : "") << "{\"a\":\"" << c.a.hex() << "\",\"b\":\"" << c.b.hex() << "\",\"kind\":\""
          << clash_kind_name(c.kind) << "\",\"value\":" << c.value << "}";
      }
      o << "]}";
      return {200, "application/json", o.str()};
    }
    if (req.path == "/api/check") {
      return {501, "application/json", "{\"error\":\"engine-backed checks are not built yet\",\"task\":\"CW-1002\"}"};
    }
    std::string rel = req.path == "/" ? "/index.html" : req.path;
    if (rel.find("..") != std::string::npos) return {400, "application/json", "{\"error\":\"bad path\"}"};
    bool ok = false;
    std::string body = read_file(web + rel, &ok);
    if (!ok) return {404, "application/json", "{\"error\":\"not found\"}"};
    return {200, type_for(rel), body};
  };
  std::printf("clearwayd on http://127.0.0.1:%d\n", port);
  std::fflush(stdout);
  if (!serve_http(port, handler)) {
    std::fprintf(stderr, "cannot listen on port %d\n", port);
    return 1;
  }
}
