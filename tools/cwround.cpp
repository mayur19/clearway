// cwround: lossless round trip through the exchange text format, in both
// directions.
#include <cstdio>
#include <sstream>

#include "cli.h"
#include "common/notimpl.h"
#include "exchange/exchange.h"

using namespace cw;

int main(int argc, char** argv) {
  GenParams g = cli::params(argc, argv);
  int rev = cli::revision(argc, argv);
  Model m = gen_model(g, rev, nullptr);
  try {
    std::stringstream first;
    write_exchange(m, first);
    std::string text1 = first.str();
    Model back = read_exchange(first);
    bool model_ok = canonical_digest(back) == canonical_digest(m);
    std::stringstream second;
    write_exchange(back, second);
    bool text_ok = second.str() == text1;
    std::printf("model->text->model %s, text->model->text %s\n", model_ok ? "PASS" : "FAIL", text_ok ? "PASS" : "FAIL");
    return model_ok && text_ok ? 0 : 1;
  } catch (const NotImplemented& e) {
    std::printf("BLOCKED %s\n", e.what());
    return 3;
  }
}
