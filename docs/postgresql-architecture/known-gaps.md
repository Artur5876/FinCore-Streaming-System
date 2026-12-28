# Known Integration Gaps

- **One quote per day.** Alpha Vantage gives only a trading day, stored as midnight UTC. Quotes are unique per `(symbol, source, timestamp)` and duplicates are ignored, so the first quote stored for a day wins and later prices that day are dropped.
- **No reconnect.** After a lost connection every write fails until the app restarts.
- **No connection pool or retry policy.**
- **One round trip per row.** Higher ingest rates may need multi-row inserts, pipelining, or `COPY`.
- **No retention or partitioning.** Tables grow without limit.
- **No migration versioning.** `migration/schema.sql` creates missing objects but does not alter existing tables.
- **Development credentials** are committed in Compose and in the C++ defaults. Set `FINCORE_DB_*` anywhere else.
