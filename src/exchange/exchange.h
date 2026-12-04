// Reader and writer for the open building-model exchange format in its
// plain-text encoding (ISO 10303-21 physical files). The target is a
// lossless round trip in both directions: model -> text -> model gives the
// same elements bit for bit, and text written by Clearway -> model -> text
// gives the same bytes (docs/SPEC.md §8).
#pragma once
#include <iosfwd>

#include "model/element.h"

namespace cw {

void write_exchange(const Model& m, std::ostream& out);
Model read_exchange(std::istream& in);

// Canonical text of a model, used to compare round trips.
std::string canonical_digest(const Model& m);

}  // namespace cw
