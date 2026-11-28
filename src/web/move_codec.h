#pragma once
// Moves cross between the page and the engine worker as one int each:
// bits 0-5 from, 6-11 to, 12-14 promotion piece type. -1 means "no move".

#include <cstdint>

#include "engine/types.h"

namespace web {

inline int32_t packMove(const chess::Move& m) {
    if (m.from == chess::NoSquare) return -1;
    return int32_t(m.from) | int32_t(m.to) << 6 | int32_t(m.promotion) << 12;
}

inline chess::Move unpackMove(int32_t v) {
    if (v < 0) return {};
    return {.from = v & 63, .to = (v >> 6) & 63, .promotion = chess::PieceType((v >> 12) & 7)};
}

}  // namespace web
