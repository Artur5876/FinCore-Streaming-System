# Project Status and Known Gaps

This is a code-backed snapshot of the repository, not a product roadmap.

## Working

- C++20 interactive application and CLI
- Alpha Vantage `GLOBAL_QUOTE` requests through libcurl
- In-process and Redis quote caching
- Bounded Redis quote history (1,000 entries)
- Synthetic in-memory order books and Redis snapshots
- Optional PostgreSQL storage of quotes and order-book snapshots
- One-shot `fincore_app postgres` commands
- Linux process/resource metrics and session latency summaries
- Unit tests, plus Redis and PostgreSQL integration tests

## Present but not integrated

- Tick streaming method in `RedisClient`
- `config/symbols.txt`; symbols are hard-coded in `main.cpp`
- Visual Paradigm diagrams under `docs/diagrams`

## Known gaps

- Alpha Vantage supplies only a trading day, stored as midnight UTC. PostgreSQL
  ignores duplicates, so it keeps the first quote stored for each symbol and day;
  later prices that day are not saved.
- Redis is mandatory at startup even though it is primarily a cache.
- PostgreSQL is not reconnected after a lost connection; restart the app.
- Order-book replacement in Redis is not atomic.
- Tick streams are unbounded; latest ticks and order-book keys have no TTL.
- The order book is derived from a quote, not real market depth.
- Alpha Vantage response parsing is string-based, not a JSON library.
- `curl_global_init`/`curl_global_cleanup` are owned per client instance, which
  is unsuitable if multiple clients or threads are introduced.
- Redis unit tests reproduce serialization instead of calling production code;
  the integration tests cover the real client.
- Development database credentials are committed in plain text.
