# Real-Time Leaderboard Engine
A runnable C++17 single-node backend with a browser dashboard, concurrent HTTP requests, and append-only score persistence. No external libraries required. Designed for macOS/Linux.

## Run from VS Code terminal (project root)
```sh
c++ -std=c++17 -O2 -pthread src/main.cpp -o leaderboard
./leaderboard
```
Open http://localhost:8080. Enter player IDs and points. Negative deltas are allowed if the resulting score is nonnegative. Stop with Ctrl+C. Restart from the same directory to restore scores.

## API examples
```sh
curl -X POST http://localhost:8080/score/alice/100
curl -X POST http://localhost:8080/score/bob/200
curl 'http://localhost:8080/leaderboard?limit=10'
curl http://localhost:8080/rank/alice
```
POST adds points, creating a player if needed. Do not blindly retry a POST: it is not idempotent. Ties are resolved by ascending player ID.

## Tests
```sh
c++ -std=c++17 -pthread tests/test.cpp -o engine_test
./engine_test
```
Alternatively use CMake: `cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure`.

## Design
Browser polls HTTP every second -> HTTP controller -> thread-safe Engine -> ordered set + map + append-only journal. A mutex serializes updates and reads; each connection uses a bounded thread-per-connection model (64 active connections). Ordered set stores negative scores and player IDs, so top K is O(K), update O(log N) excluding disk I/O, and individual rank O(N) because standard set iterators do not support order statistics. Space O(N), journal O(number of updates). The journal is flushed before publishing an update, but is not fsync-backed and is not guaranteed against power loss. Run only one process per journal. The HTTP server is deliberately minimal, localhost-only, and not production hardened.

## Next steps / HLD
Replace the ranking repository with Redis sorted sets for logarithmic rank; use PostgreSQL for durable score events with unique event IDs, transactional outbox and replay. Add WebSocket or SSE notifications, period-specific leaderboards, authentication, load balancing and benchmarks. Global ranking across shards requires a deliberate merge/rank strategy. These are planned extensions, not implemented features. Current UI uses polling rather than WebSockets. No Redis, PostgreSQL or Docker required for this MVP.
