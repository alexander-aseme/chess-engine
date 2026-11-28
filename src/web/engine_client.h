#pragma once
// Browser build only: runs the computer's search in a Web Worker
// (engine_worker.js, built from engine_worker.cpp) instead of on the page's
// thread, so the board keeps drawing and responding while the computer thinks.

#include <cstdint>
#include <span>

#include "engine/search.h"
#include "engine/types.h"

namespace web {

// Called on the page's thread when a search finishes. `best` has from ==
// NoSquare if there was no legal move. `failed` means the worker couldn't run
// (it failed to load, for example); the caller should search some other way.
using EngineResultFn = void (*)(void* user, int token, chess::Move best, bool failed);

// Starts the worker; `onResult` receives every search result.
void engineInit(EngineResultFn onResult, void* user);

// False if the worker couldn't be created or has failed.
bool engineAvailable();

// Searches the position reached from the starting position by `moves`.
// The result comes back through onResult with the same token.
void engineSearch(int token, std::span<const chess::Move> moves, const chess::SearchLimits& limits);

// Abandons a running search right away: a worker can't read messages mid-search,
// so a busy one is replaced by a fresh worker (which starts with an empty table).
void engineCancel();

// New game: forget what earlier searches learned.
void engineClear();

}  // namespace web
