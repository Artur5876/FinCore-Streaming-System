# FinCore Streaming System

FinCore is a C++20 market-data prototype. It fetches quotes from Alpha Vantage,
caches them in Redis, derives a small synthetic order book, optionally stores
quotes and snapshots in PostgreSQL, and exposes the workflow and process metrics
through an interactive CLI.

Redis is required. PostgreSQL is optional: if it is unavailable, the app says so
and continues. See [Project status](docs/project-status.md) for known gaps.

## Active data flow

```text
CLI fetch
   |
   v
Redis quote cache -- miss --> Alpha Vantage client cache -- miss --> HTTP API
   |                                      |
   +--------------- quote <---------------+
                         |
                         +--> Redis quote + bounded history
                         +--> synthetic 5-level OrderBook
                                      |
                                      +--> Redis book snapshot
                                      +--> PostgreSQL quote + snapshot (optional)
```

Redis quote entries expire after 60 seconds by default. Reads do not extend the
TTL. The Alpha Vantage client also has an in-process cache whose TTL is set from
`POLL_SECONDS` (60 seconds by default).

## Requirements

- Linux (process metrics read Linux `/proc` and `getrusage` data)
- CMake 3.20 or newer
- A C++20 compiler
- libcurl and libpq (PostgreSQL client) development files
- hiredis and redis-plus-plus
- Git and network access during the first CMake configure (GoogleTest is fetched)
- Redis 7, locally installed or run with Docker
- Optional: PostgreSQL 15 or newer, easiest through Docker

On Debian/Ubuntu, `./scripts/install_deps.sh` installs the build dependencies
(it uses `sudo` and builds redis-plus-plus from source if it is missing).

## Quick start

Start PostgreSQL and Redis:

```bash
./scripts/run_docker.sh
```

If Redis already runs on this machine, port 6379 is taken; start only the
database with `./scripts/run_docker.sh postgres`.

Configure and build:

```bash
cmake -S . -B build
cmake --build build -j
```

Run with an Alpha Vantage API key:

```bash
AV_API_KEY=your_key ./build/fincore_app
```

The program defaults to Alpha Vantage's `demo` key, which may not serve the
hard-coded symbols. The active symbols are `AAPL`, `MSFT`, and `GOOGL` and are
currently defined in `src/core/main.cpp`; `config/symbols.txt` is not loaded.

At the prompt, try:

```text
redis status
fetch AAPL
book AAPL
stats
quit
```

## Runtime configuration

| Variable | Default | Purpose |
| --- | --- | --- |
| `AV_API_KEY` | `demo` | Alpha Vantage API key |
| `REDIS_HOST` | `127.0.0.1` | Redis host |
| `REDIS_PORT` | `6379` | Redis port |
| `REDIS_QUOTE_TTL_SECONDS` | `60` | Redis quote TTL |
| `POLL_SECONDS` | `60` | CLI polling default and API-client cache TTL |
| `FINCORE_DB_HOST` | `127.0.0.1` | PostgreSQL host |
| `FINCORE_DB_PORT` | `5434` | PostgreSQL port |
| `FINCORE_DB_NAME` | `mydb` | Database name |
| `FINCORE_DB_USER` | `StaticGhost` | Database user |
| `FINCORE_DB_PASSWORD` | development password | Database password |

An invalid port or duration stops the program at startup with an error message.
The database port is 5434 so it does not collide with a system PostgreSQL.

## Test

```bash
ctest --test-dir build -j 4 --output-on-failure
```

Integration tests use the configured Redis and PostgreSQL, remove their own data,
and skip when a service is unavailable. Add `-LE integration` for unit tests only.

## Documentation

- [Architecture](docs/architecture.md)
- [Development and testing](docs/development.md)
- [CLI reference](docs/cli-reference.md)
- [Redis caching details](docs/redis-caching.md)
- [PostgreSQL storage](docs/postgresql-architecture/README.md)
- [Project status and known gaps](docs/project-status.md)

## Repository layout

```text
include/             Public C++ headers
src/api/             Alpha Vantage HTTP client
src/cli/             Interactive CLI and process metrics
src/core/            Entry point and in-memory order book
src/storage/         Redis client and PostgreSQL adapter
src/domain/          Fixed-point decimal and domain validation
tests/unit/          Unit tests
tests/integration/   Redis and PostgreSQL integration tests
migration/           PostgreSQL schema
scripts/             Build, run, and dependency helpers
docker/              Compose configuration
docs/                Design and operator documentation
```

## Security note

`docker/docker-compose.yml` and the matching defaults in
`pg_connection.hpp` contain development-only PostgreSQL credentials.
Do not reuse them outside a local environment. The Alpha Vantage API key is read
from the environment; avoid committing it to the repository.
