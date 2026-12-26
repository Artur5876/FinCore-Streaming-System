# Development and Testing

## Supported build path

Use CMake as the authoritative build system:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build -j 4 --output-on-failure
```

`./scripts/build.sh` runs the first two steps; `./scripts/build_and_run.sh` also
starts the app. The first configure fetches GoogleTest v1.14.0 from GitHub. An offline first
configure will therefore fail unless that dependency is already available.

The build enables `-Wall -Wextra -Wpedantic` and requires C++20. CMake searches
for packaged redis-plus-plus/hiredis targets first, then common `/usr` and
`/usr/local` locations.

## Dependencies

On a Debian-family system, the active application needs equivalents of:

- `build-essential`, `cmake`, and `git`
- libcurl development headers
- libpq development headers
- hiredis development headers/library
- redis-plus-plus headers/library
- Redis tools or Docker for a runtime Redis instance

`./scripts/install_deps.sh` installs these. It uses `sudo`, and builds
redis-plus-plus from source when it is missing because Debian has no package.

## Running Redis and PostgreSQL

```bash
./scripts/run_docker.sh            # both services
./scripts/run_docker.sh postgres   # only one of them
```

PostgreSQL listens on 127.0.0.1:5434 and Redis on 127.0.0.1:6379. Set
`FINCORE_DB_PORT` or `REDIS_PORT` to change them; the app reads the same variables.

Docker applies `migration/schema.sql` only when the PostgreSQL volume is empty.
The script can be re-run safely, so apply it to an existing database with:

```bash
docker compose -f docker/docker-compose.yml exec -T postgres \
  psql -U StaticGhost -d mydb < migration/schema.sql
```

Stop the services while retaining their named volumes:

```bash
docker compose -f docker/docker-compose.yml down
```

Adding `-v` deletes the Redis and PostgreSQL named volumes and their data.

## Tests

| Target | Coverage |
| --- | --- |
| `order_book_test` | Book mutations, validation, prices, volume, snapshots |
| `process_metrics_test` | Deltas, formatting, session summaries/percentiles |
| `fincore_cli_test` | Command parsing and orchestration with service fakes |
| `alpha_vantage_client_test` | Parsing and client-cache behavior with fake fetches |
| `domain_model_test` | Fixed-point decimal and domain validation |
| `postgres_cli_test` | PostgreSQL command parsing with a fake repository |
| `test_redis_client` | Stand-alone serialization logic fake |
| `redis_client_integration_test` | Real Redis commands, TTL, and history |
| `postgres_repository_integration_test` | Real inserts, duplicates, rollback, reads |

Run one suite with CTest's regex filtering, for example:

```bash
ctest --test-dir build -R order_book --output-on-failure
```

Integration tests carry the `integration` label (`-L integration` to select,
`-LE integration` to exclude). They skip when their service is unavailable, so
check for skipped tests before relying on a green run.

## Change checklist

Before submitting a change:

1. Configure and build through CMake.
2. Run all unit tests.
3. If storage behavior changed, run the integration tests
   against the Compose services.
4. Update the key schema and CLI docs when commands or stored fields change.
5. Keep secrets and local build output out of version control.
