// A small blocking HTTP/1.1 server for the local viewer. One request per
// connection, loopback only.
#pragma once
#include <functional>
#include <string>

namespace cw {

struct HttpRequest {
  std::string method, path, query;
};

struct HttpResponse {
  int status = 200;
  std::string content_type = "application/json";
  std::string body;
};

using HttpHandler = std::function<HttpResponse(const HttpRequest&)>;

// Serves until the process is stopped. Returns false if it cannot bind.
bool serve_http(int port, const HttpHandler& handler);

std::string query_param(const std::string& query, const std::string& key);

}  // namespace cw
