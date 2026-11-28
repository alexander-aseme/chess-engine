// Message loop of the engine worker; linked into engine_worker.js with --pre-js.
//
// Page -> worker:
//   {type: 'search', token, moves: Int32Array, limits: {maxDepth, timeMs, evalNoise,
//    seedLo, seedHi, quiescence, blunderPercent, blunderMaxLoss}}
//   {type: 'clear'}                       new game: forget earlier searches
// Worker -> page:
//   {type: 'result', token, move}         packed move (src/web/move_codec.h), -1 if none
//
// Messages that arrive while the WebAssembly module is still loading wait in a queue.

var engineQueue = [];
var engineReady = false;

function engineHandle(msg) {
  if (msg.type === 'clear') {
    _engine_clear();
  } else if (msg.type === 'search') {
    var moves = msg.moves;
    var ptr = _malloc(Math.max(1, moves.length) * 4);
    HEAP32.set(moves, ptr >> 2);
    var l = msg.limits;
    var move = _engine_search(ptr, moves.length, l.maxDepth, l.timeMs, l.evalNoise,
                              l.seedLo, l.seedHi, l.quiescence, l.blunderPercent, l.blunderMaxLoss);
    _free(ptr);
    postMessage({type: 'result', token: msg.token, move: move});
  }
}

Module['onRuntimeInitialized'] = function () {
  engineReady = true;
  engineQueue.splice(0).forEach(engineHandle);
};

self.onmessage = function (e) {
  if (engineReady) engineHandle(e.data);
  else engineQueue.push(e.data);
};
