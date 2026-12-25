#pragma once
#include <opxy/ui/PageHeader.hpp>

namespace tesla {
// Matches resources.display in definition.json: paths, points, nodes, texts, palette.
using Frame = opxy::draw::Frame<4, 64, 146, 16, 16>;
struct DisplayState { opxy::u32 phase, lfo_phase; opxy::draw::PageHeader header; };
}
