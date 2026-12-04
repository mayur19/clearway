#include "server/http.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <sstream>

namespace cw {

namespace {

const char* reason(int status) {
  switch (status) {
    case 200: return "OK";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 501: return "Not Implemented";
    default: return "Error";
  }
}

void handle(int c, const HttpHandler& handler) {
  std::string in;
  char buf[4096];
  while (in.find("\r\n\r\n") == std::string::npos && in.size() < 16384) {
    ssize_t n = read(c, buf, sizeof buf);
    if (n <= 0) return;
    in.append(buf, static_cast<size_t>(n));
  }
  std::istringstream line(in.substr(0, in.find("\r\n")));
  HttpRequest req;
  std::string target, version;
  line >> req.method >> target >> version;
  HttpResponse res;
  if (req.method.empty() || target.empty() || target[0] != '/') {
    res = {400, "application/json", "{\"error\":\"bad request\"}"};
  } else {
    auto q = target.find('?');
    req.path = target.substr(0, q);
    if (q != std::string::npos) req.query = target.substr(q + 1);
    res = handler(req);
  }
  std::ostringstream out;
  out << "HTTP/1.1 " << res.status << ' ' << reason(res.status) << "\r\nContent-Type: " << res.content_type
      << "\r\nContent-Length: " << res.body.size() << "\r\nConnection: close\r\n\r\n"
      << res.body;
  std::string s = out.str();
  size_t sent = 0;
  while (sent < s.size()) {
    ssize_t n = write(c, s.data() + sent, s.size() - sent);
    if (n <= 0) break;
    sent += static_cast<size_t>(n);
  }
}

}  // namespace

bool serve_http(int port, const HttpHandler& handler) {
  signal(SIGPIPE, SIG_IGN);
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) return false;
  int one = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(static_cast<uint16_t>(port));
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0 || listen(fd, 16) != 0) {
    close(fd);
    return false;
  }
  for (;;) {
    int c = accept(fd, nullptr, nullptr);
    if (c < 0) continue;
    handle(c, handler);
    close(c);
  }
}

std::string query_param(const std::string& query, const std::string& key) {
  std::istringstream ss(query);
  std::string kv;
  while (std::getline(ss, kv, '&')) {
    auto eq = kv.find('=');
    if (eq != std::string::npos && kv.substr(0, eq) == key) return kv.substr(eq + 1);
  }
  return "";
}

}  // namespace cw
