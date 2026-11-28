#include "web/engine_client.h"

#include <emscripten/emscripten.h>

#include <vector>

#include "web/move_codec.h"

namespace {

web::EngineResultFn gOnResult = nullptr;
void* gUser = nullptr;

}  // namespace

// The worker lives in Module.chessEngine. engine_worker.js sits next to chess.js,
// so locateFile() finds it wherever the page is served from.
EM_JS(int, js_engine_start, (), {
  var old = Module.chessEngine;
  if (old) old.terminate();
  Module.chessEngine = null;
  if (Module.chessEngineFailed || typeof Worker === 'undefined') return 0;
  var url = typeof locateFile === 'function' ? locateFile('engine_worker.js') : 'engine_worker.js';
  var worker;
  try {
    worker = new Worker(url);
  } catch (e) {
    console.error('Chess engine worker could not start:', e);
    Module.chessEngineFailed = true;
    return 0;
  }
  worker.busyToken = null;
  worker.onmessage = function (e) {
    var d = e.data;
    if (d.type !== 'result' || worker !== Module.chessEngine) return;
    worker.busyToken = null;
    _chess_engine_result(d.token, d.move, 0);
  };
  worker.onerror = function (e) {
    console.error('Chess engine worker failed:', e.message || e);
    Module.chessEngineFailed = true;
    var token = worker.busyToken;
    if (worker === Module.chessEngine) Module.chessEngine = null;
    worker.terminate();
    if (token !== null) _chess_engine_result(token, -1, 1);
  };
  Module.chessEngine = worker;
  return 1;
});

EM_JS(int, js_engine_available, (), { return Module.chessEngine ? 1 : 0; });

EM_JS(void, js_engine_search, (int token, const int32_t* moves, int count, int maxDepth, int timeMs,
                               int evalNoise, uint32_t seedLo, uint32_t seedHi, int quiescence,
                               int blunderPercent, int blunderMaxLoss), {
  var worker = Module.chessEngine;
  if (!worker) { _chess_engine_result(token, -1, 1); return; }
  worker.busyToken = token;
  worker.postMessage({
    type: 'search',
    token: token,
    moves: HEAP32.slice(moves >> 2, (moves >> 2) + count),
    limits: {
      maxDepth: maxDepth, timeMs: timeMs, evalNoise: evalNoise,
      seedLo: seedLo >>> 0, seedHi: seedHi >>> 0, quiescence: quiescence,
      blunderPercent: blunderPercent, blunderMaxLoss: blunderMaxLoss
    }
  });
});

EM_JS(int, js_engine_busy, (), {
  var worker = Module.chessEngine;
  return worker && worker.busyToken !== null ? 1 : 0;
});

EM_JS(void, js_engine_clear, (), {
  if (Module.chessEngine) Module.chessEngine.postMessage({type: 'clear'});
});

extern "C" EMSCRIPTEN_KEEPALIVE void chess_engine_result(int token, int32_t move, int failed) {
    if (gOnResult) gOnResult(gUser, token, web::unpackMove(move), failed != 0);
}

namespace web {

void engineInit(EngineResultFn onResult, void* user) {
    gOnResult = onResult;
    gUser = user;
    js_engine_start();
}

bool engineAvailable() { return js_engine_available() != 0; }

void engineSearch(int token, std::span<const chess::Move> moves, const chess::SearchLimits& limits) {
    std::vector<int32_t> packed;
    packed.reserve(moves.size());
    for (const chess::Move& m : moves) packed.push_back(packMove(m));
    js_engine_search(token, packed.data(), int(packed.size()), limits.maxDepth, int(limits.timeMs),
                     limits.evalNoise, uint32_t(limits.seed), uint32_t(limits.seed >> 32),
                     limits.quiescence ? 1 : 0, limits.blunderPercent, limits.blunderMaxLoss);
}

void engineCancel() {
    if (js_engine_busy()) js_engine_start();  // the new worker has an empty table, as after engineClear()
}

void engineClear() { js_engine_clear(); }

}  // namespace web
