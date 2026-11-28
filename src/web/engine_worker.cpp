// The engine on its own, built as engine_worker.js/.wasm for the browser. It runs
// in a Web Worker (see engine_worker_pre.js), so the page keeps drawing and
// taking input while the computer thinks, without needing SharedArrayBuffer and
// the cross-origin isolation headers that threads would.

#include <emscripten/emscripten.h>

#include <cstdint>
#include <vector>

#include "engine/board.h"
#include "engine/search.h"
#include "engine/tt.h"
#include "web/move_codec.h"

namespace {

// Kept between searches, so each move builds on what earlier ones learned (the
// same as the desktop game's table). engine_clear() empties it for a new game.
chess::TranspositionTable table{32};

}  // namespace

extern "C" {

// Searches the position reached by playing `moves` (packed, see move_codec.h)
// from the starting position, and returns the packed best move or -1. The whole
// game is replayed so lines that repeat an earlier position are scored as draws.
EMSCRIPTEN_KEEPALIVE int32_t engine_search(const int32_t* moves, int count, int maxDepth, int timeMs,
                                           int evalNoise, uint32_t seedLo, uint32_t seedHi,
                                           int quiescence, int blunderPercent, int blunderMaxLoss) {
    std::vector<chess::Board> history(1);
    history.reserve(std::size_t(count) + 1);
    for (int i = 0; i < count; ++i) {
        chess::Board next = history.back();
        next.makeMove(web::unpackMove(moves[i]));
        history.push_back(next);
    }
    chess::SearchLimits limits{.maxDepth = maxDepth,
                               .timeMs = timeMs,
                               .evalNoise = evalNoise,
                               .seed = uint64_t(seedHi) << 32 | seedLo,
                               .quiescence = quiescence != 0,
                               .blunderPercent = blunderPercent,
                               .blunderMaxLoss = blunderMaxLoss};
    return web::packMove(chess::search(history, limits, nullptr, {}, &table).best);
}

EMSCRIPTEN_KEEPALIVE void engine_clear() { table.clear(); }

}  // extern "C"
